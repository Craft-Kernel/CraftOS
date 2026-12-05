#include <cpu.h>
#include <io.h>
#include <net.h>
#include <string.h>
#include <task.h>

/*
 * the scheduler: it shares the one cpu out between all the tasks, a slice at
 * a time.
 *
 * the trick is that a task that isn't running is always paused inside an
 * interrupt. its stack holds everything the interrupt stub saved (a struct
 * regs), and its esp points at that. so switching tasks is just a matter of
 * handing interrupt_handler a different task's esp to return to: the stub
 * pops that task's registers instead, and off it goes.
 *
 * a brand new task doesn't have a saved frame yet, so we build one by hand,
 * as if it had been interrupted right at the start of task_start. that calls
 * the real entry point, and tidies up if it ever returns.
 *
 * interrupt handlers use the task table too, so normal code only changes it
 * with interrupts switched off (irq_save).
 *
 * user threads (craftos's) work the same way, except that they were
 * interrupted in ring 3, so the frame also holds their ring 3 stack, and the
 * iret drops them straight back down to ring 3. for that to work, the cpu has
 * to know where each thread's kernel stack is, so every switch updates the
 * tss with the incoming thread's.
 *
 * every task also gets its own floating point registers. most of the kernel
 * never touches floating point, but the javascript engine does, so on every
 * switch the outgoing task's x87 state is saved (fnsave) and the incoming
 * one's put back (frstor). that's 108 bytes each way, a hundred times a
 * second, which is nothing.
 */

/*
 * AI Contribution (Bug Fix): the bottom word of each stack holds
 * STACK_CANARY. the stacks sit right next to each other with nothing in
 * between, and interrupts (the network card's, mostly) run on whichever one
 * they land on, so running off the end of one used to quietly scribble over
 * the next thread's saved registers, and something would crash much later for
 * no visible reason. the scheduler checks the canary every time it switches
 * away from a thread, and panics with the thread's name the moment it's been
 * overwritten.
 */
#define STACK_SIZE   32768
#define STACK_CANARY 0xC4AF57ACu

static struct task tasks[MAX_TASKS];
static uint8_t stacks[MAX_TASKS][STACK_SIZE] __attribute__((aligned(16)));

#define FPU_STATE 108
static uint8_t fpu_state[MAX_TASKS][FPU_STATE] __attribute__((aligned(16)));
static uint8_t fpu_clean[FPU_STATE] __attribute__((aligned(16)));

/*
 * switches the floating point unit on properly: no emulation (em off), proper
 * waiting and error reporting (mp and ne on), and no lazy switching (ts off).
 * then it makes a clean starting state for new tasks, with every exception
 * masked and rounding set to double precision, so sums come out exactly the
 * way javascript's 64-bit numbers expect.
 */
static void fpu_init(void)
{
    uint32_t cr0;
    __asm__ volatile("mov %%cr0, %0" : "=r"(cr0));
    cr0 &= ~((1u << 2) | (1u << 3));
    cr0 |= (1u << 1) | (1u << 5);
    __asm__ volatile("mov %0, %%cr0" : : "r"(cr0));
    uint16_t control = 0x027F;
    __asm__ volatile("fninit; fldcw %0" : : "m"(control));
    __asm__ volatile("fnsave %0" : "=m"(fpu_clean));
    __asm__ volatile("frstor %0" : : "m"(fpu_clean));
}

static int current = -1;
static int idle_slot;
static int next_pid = 2;
static uint32_t window_start;

/* ---- lookups ---- */

static int slot_of(int pid)
{
    for (int i = 0; i < MAX_TASKS; i++)
        if (tasks[i].state != TASK_FREE && tasks[i].pid == pid)
            return i;
    return -1;
}

struct task *task_by_pid(int pid)
{
    int s = slot_of(pid);
    return s < 0 ? 0 : &tasks[s];
}

struct task *task_current(void)
{
    return &tasks[current];
}

void task_rename(int pid, const char *name)
{
    struct task *t = task_by_pid(pid);
    if (t)
        strlcpy(t->name, name, sizeof(t->name));
}

/* ---- creating and removing ---- */

static int free_slot(void)
{
    for (int i = 0; i < MAX_TASKS; i++)
        if (tasks[i].state == TASK_FREE)
            return i;
    return -1;
}

void task_exit(void)
{
    uint32_t flags = irq_save();
    tasks[current].state = TASK_DEAD;
    irq_restore(flags);
    for (;;)
        task_yield();
}

static void task_start(void)
{
    tasks[current].entry();
    task_exit();
}

/*
 * builds the pretend interrupt frame for a new task. from the top of its
 * stack down: a dummy return address for task_start, then exactly what the
 * interrupt stub would have left behind, in the order it pops it back off.
 * the saved eflags (0x202) has interrupts switched on.
 */
static int make_thread(int slot, int pid, const char *name, void (*entry)(void))
{
    *(uint32_t *)stacks[slot] = STACK_CANARY;
    uint32_t *sp = (uint32_t *)(stacks[slot] + STACK_SIZE);
    *--sp = 0;
    *--sp = 0x202;
    *--sp = 0x08;
    *--sp = (uint32_t)task_start;
    *--sp = 0;
    *--sp = 0;
    for (int i = 0; i < 8; i++)
        *--sp = 0;
    for (int i = 0; i < 4; i++)
        *--sp = 0x10;

    struct task *t = &tasks[slot];
    memset(t, 0, sizeof(*t));
    memcpy(fpu_state[slot], fpu_clean, FPU_STATE);
    t->pid = pid;
    t->kind = TASK_THREAD;
    t->user = false;
    t->esp = (uint32_t)sp;
    t->entry = entry;
    t->started = timer_ticks();
    strlcpy(t->name, name, sizeof(t->name));
    t->state = TASK_READY;
    return pid;
}

int task_spawn(const char *name, void (*entry)(void))
{
    uint32_t flags = irq_save();
    int slot = free_slot();
    int pid = slot < 0 ? TASK_ERR_FULL : make_thread(slot, next_pid++, name, entry);
    irq_restore(flags);
    return pid;
}

/*
 * a user thread's pretend frame is the same idea, except it looks like it
 * was interrupted in ring 3: the ring 3 stack and data segments go on top,
 * and cs is craftos's code segment, so the iret drops straight into ring 3
 * at eip, with esp as its stack.
 */
static int make_user_thread(int slot, int pid, const char *name, uint32_t eip, uint32_t esp)
{
    *(uint32_t *)stacks[slot] = STACK_CANARY;    /* AI Contribution (Bug Fix) */
    uint32_t *sp = (uint32_t *)(stacks[slot] + STACK_SIZE);
    *--sp = USER_DS;
    *--sp = esp;
    *--sp = 0x202;
    *--sp = USER_CS;
    *--sp = eip;
    *--sp = 0;
    *--sp = 0;
    for (int i = 0; i < 8; i++)
        *--sp = 0;
    for (int i = 0; i < 4; i++)
        *--sp = USER_DS;

    struct task *t = &tasks[slot];
    memset(t, 0, sizeof(*t));
    memcpy(fpu_state[slot], fpu_clean, FPU_STATE);
    t->pid = pid;
    t->kind = TASK_THREAD;
    t->user = true;
    t->esp = (uint32_t)sp;
    t->started = timer_ticks();
    strlcpy(t->name, name, sizeof(t->name));
    t->state = TASK_READY;
    return pid;
}

int task_spawn_user(const char *name, uint32_t eip, uint32_t esp)
{
    uint32_t flags = irq_save();
    int slot = free_slot();
    int pid = slot < 0 ? TASK_ERR_FULL : make_user_thread(slot, next_pid++, name, eip, esp);
    irq_restore(flags);
    return pid;
}

int task_add_app(const char *name)
{
    uint32_t flags = irq_save();
    int slot = free_slot();
    int pid = TASK_ERR_FULL;
    if (slot >= 0) {
        struct task *t = &tasks[slot];
        memset(t, 0, sizeof(*t));
        t->pid = pid = next_pid++;
        t->kind = TASK_APP;
        t->user = true;
        t->started = timer_ticks();
        strlcpy(t->name, name, sizeof(t->name));
        t->state = TASK_READY;
    }
    irq_restore(flags);
    return pid;
}

void task_remove(int pid)
{
    uint32_t flags = irq_save();
    int s = slot_of(pid);
    if (s >= 0 && tasks[s].kind == TASK_APP)
        tasks[s].state = TASK_FREE;
    irq_restore(flags);
}

/* ---- kill, pause, resume ---- */

bool task_is_kernel(int pid)
{
    return pid == 0 || pid == 1;
}

/*
 * killing a kernel task is allowed, but only on purpose: task_kill says no,
 * and the os asks the user first before calling this one instead. whatever
 * happens next gets dealt with in task_schedule.
 */
int task_kill_anyway(int pid)
{
    int s = slot_of(pid);
    if (s < 0 || tasks[s].state == TASK_DEAD)
        return TASK_ERR_NO_SUCH;

    uint32_t flags = irq_save();
    tasks[s].state = TASK_DEAD;
    irq_restore(flags);
    tcp_drop_task(pid);     /* AI Contribution (Bug Fix): give back its sockets */

    if (s == current)
        task_yield();
    return 0;
}

/*
 * ends a task. the kernel's own tasks are protected. an app's entry just
 * comes off the list (craftos closes its window itself before it asks), and
 * a thread gets marked dead, so the scheduler can give its slot back once
 * it's off the cpu.
 */
int task_kill(int pid)
{
    if (task_is_kernel(pid))
        return TASK_ERR_PROTECTED;
    int s = slot_of(pid);
    if (s < 0 || tasks[s].state == TASK_DEAD)
        return TASK_ERR_NO_SUCH;

    if (tasks[s].kind == TASK_APP) {
        task_remove(pid);
        return 0;
    }

    uint32_t flags = irq_save();
    tasks[s].state = TASK_DEAD;
    irq_restore(flags);
    tcp_drop_task(pid);     /* AI Contribution (Bug Fix): give back its sockets */
    if (s == current)
        task_yield();
    return 0;
}

/*
 * craftos has stopped, so everything that belonged to it goes: its threads
 * get marked dead (the scheduler tidies them up), and its apps just come off
 * the list.
 */
void task_kill_user(void)
{
    uint32_t flags = irq_save();
    for (int i = 0; i < MAX_TASKS; i++) {
        if (tasks[i].state == TASK_FREE || !tasks[i].user)
            continue;
        tasks[i].state = tasks[i].kind == TASK_APP ? TASK_FREE : TASK_DEAD;
    }
    irq_restore(flags);

    /*
     * AI Contribution (Bug Fix): and every connection craftos had open goes
     * too, or a restart would leave them all taken. only user threads ever
     * open sockets, so dropping by pid for each one catches them all.
     */
    for (int i = 0; i < MAX_TASKS; i++)
        if (tasks[i].user && tasks[i].kind == TASK_THREAD)
            tcp_drop_task(tasks[i].pid);
}

bool task_user_alive(void)
{
    for (int i = 0; i < MAX_TASKS; i++)
        if (tasks[i].user && tasks[i].kind == TASK_THREAD &&
            tasks[i].state != TASK_FREE && tasks[i].state != TASK_DEAD)
            return true;
    return false;
}

static int set_paused(int pid, bool pause)
{
    if (task_is_kernel(pid))
        return TASK_ERR_PROTECTED;
    int s = slot_of(pid);
    if (s < 0 || tasks[s].state == TASK_DEAD)
        return TASK_ERR_NO_SUCH;
    if (tasks[s].kind != TASK_THREAD)
        return TASK_ERR_NOT_THREAD;

    uint32_t flags = irq_save();
    if (pause)
        tasks[s].state = TASK_PAUSED;
    else if (tasks[s].state == TASK_PAUSED)
        tasks[s].state = TASK_READY;
    irq_restore(flags);
    return 0;
}

int task_pause(int pid)
{
    return set_paused(pid, true);
}

int task_resume(int pid)
{
    return set_paused(pid, false);
}

/* ---- listing ---- */

int task_snapshot(struct task **out, int max)
{
    int n = 0;
    for (int i = 0; i < MAX_TASKS && n < max; i++) {
        if (tasks[i].state == TASK_FREE || tasks[i].state == TASK_DEAD)
            continue;
        int j = n++;
        while (j > 0 && out[j - 1]->pid > tasks[i].pid) {
            out[j] = out[j - 1];
            j--;
        }
        out[j] = &tasks[i];
    }
    return n;
}

/* ---- giving up the cpu ---- */

void task_yield(void)
{
    if (current >= 0)
        __asm__ volatile("int %0" : : "i"(TASK_YIELD_VECTOR));
    else
        __asm__ volatile("hlt");
}

void task_wait(void)
{
    if (current < 0) {
        __asm__ volatile("hlt");
        return;
    }
    uint32_t flags = irq_save();
    tasks[current].state = TASK_WAITING;
    irq_restore(flags);
    task_yield();
}

void task_sleep(uint32_t ticks)
{
    uint32_t flags = irq_save();
    tasks[current].state = TASK_SLEEPING;
    tasks[current].wake_tick = timer_ticks() + ticks;
    irq_restore(flags);
    task_yield();
}

void task_wake_waiting(void)
{
    for (int i = 0; i < MAX_TASKS; i++)
        if (tasks[i].state == TASK_WAITING)
            tasks[i].state = TASK_READY;
}

/* ---- the scheduler itself ---- */

/*
 * once a second, each task's tick count becomes a cpu percentage. a task gets
 * charged for every timer tick that lands while it's the one running, so
 * whatever the idle task ends up with is the time nobody else wanted.
 */
static void account(uint32_t now)
{
    tasks[current].ticks++;
    tasks[current].window_ticks++;

    uint32_t span = now - window_start;
    if (span < timer_hz())
        return;
    for (int i = 0; i < MAX_TASKS; i++) {
        tasks[i].cpu_percent = tasks[i].window_ticks * 100 / span;
        tasks[i].window_ticks = 0;
    }
    window_start = now;
}

/*
 * picks who runs next, round robin: starting just after the current task,
 * take the first one that's ready. the idle task only gets a go when nothing
 * else is ready, and dead tasks hand their slot back once they're safely off
 * the cpu.
 *
 * if someone insisted on killing a kernel task, this is where it catches up
 * with them. without pid 1 (slot 0) the shell and desktop are gone, so the
 * kernel panics. without the idle task, there's nothing to fall back on when
 * everyone else is waiting, so the cpu just stays with whoever had it and
 * spins instead of resting.
 */
uint32_t task_schedule(uint32_t esp, bool tick)
{
    if (current < 0)
        return esp;

    uint32_t now = timer_ticks();
    tasks[current].esp = esp;
    if (tick)
        account(now);

    if (tasks[0].state == TASK_DEAD)
        panic("the kernel task (pid 1) was killed");

    /*
     * AI Contribution (Bug Fix): slot 0 runs on the boot stack, so it has no
     * canary of its own to check
     */
    if (current != 0 && tasks[current].kind == TASK_THREAD &&
        *(uint32_t *)stacks[current] != STACK_CANARY) {
        static char why[64];
        ksnprintf(why, sizeof(why), "task %d (%s) ran out of stack", tasks[current].pid, tasks[current].name);
        panic(why);
    }

    /*
     * a user thread that's asked not to be swapped out keeps the cpu through
     * timer ticks (but not if it gives up its turn itself, or dies)
     */
    if (tick && tasks[current].no_preempt > 0 && tasks[current].state == TASK_READY)
        return esp;

    for (int i = 0; i < MAX_TASKS; i++) {
        struct task *t = &tasks[i];
        if (t->state == TASK_SLEEPING && (int32_t)(now - t->wake_tick) >= 0)
            t->state = TASK_READY;
        if (t->state == TASK_DEAD && i != current)
            t->state = TASK_FREE;
    }

    int next = -1;
    for (int i = 1; i <= MAX_TASKS; i++) {
        int s = (current + i) % MAX_TASKS;
        if (s != idle_slot && tasks[s].kind == TASK_THREAD && tasks[s].state == TASK_READY) {
            next = s;
            break;
        }
    }

    if (next < 0) {
        bool idle_alive = tasks[idle_slot].pid == 0 && tasks[idle_slot].kind == TASK_THREAD &&
                          tasks[idle_slot].state != TASK_FREE && tasks[idle_slot].state != TASK_DEAD;
        if (idle_alive)
            next = idle_slot;
        else if (tasks[current].state != TASK_DEAD && tasks[current].state != TASK_FREE)
            next = current;
        else
            panic("no tasks left to run");
    }

    if (next != current) {
        __asm__ volatile("fnsave %0" : "=m"(fpu_state[current]));
        __asm__ volatile("frstor %0" : : "m"(fpu_state[next]));
    }
    current = next;
    tss_set_kernel_stack((uint32_t)(stacks[next] + STACK_SIZE));
    return tasks[next].esp;
}

static void idle_main(void)
{
    for (;;) {
        __asm__ volatile("hlt");
        task_yield();
    }
}

/*
 * the code that's already running (kernel_main, still on the boot stack)
 * becomes pid 1 in slot 0. we don't know its esp yet; that gets saved the
 * first time the scheduler switches away from it.
 */
void tasks_init(void)
{
    fpu_init();
    struct task *k = &tasks[0];
    k->pid = 1;
    k->kind = TASK_THREAD;
    k->state = TASK_READY;
    strlcpy(k->name, "kernel", sizeof(k->name));

    idle_slot = 1;
    make_thread(idle_slot, 0, "idle", idle_main);

    window_start = timer_ticks();
    current = 0;
}
