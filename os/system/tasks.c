#include <cpu.h>
#include <heap.h>
#include <io.h>
#include <stdarg.h>
#include <string.h>
#include <sys.h>
#include <task.h>

/*
 * tasks, from craftos's side. the kernel keeps the real task list and does
 * the scheduling, so most of this is asking it things through system calls.
 * craftos only keeps two lists of its own: the stacks it handed out to its
 * threads (so it can have them back once a thread ends), and how to close
 * each desktop app, since the kernel has no idea what a window is.
 */

/* ---- craftos's main thread ---- */

static int main_pid;

/* called once at startup, from the main thread itself. */
void tasks_init(void)
{
    main_pid = syscall0(SYS_TASK_SELF);
}

int task_main_pid(void)
{
    return main_pid;
}

bool task_is_system(int pid)
{
    return pid == main_pid;
}

/* ---- the task list ---- */

static struct task snapshot[MAX_TASKS];

/*
 * a copy of the kernel's list, in pid order. our struct task is exactly the
 * public part the kernel copies out (struct task_info), so it lands straight
 * in our own array.
 */
int task_snapshot(struct task **out, int max)
{
    int n = syscall2(SYS_TASK_LIST, (uint32_t)snapshot, MAX_TASKS);
    if (n < 0)
        n = 0;
    if (n > max)
        n = max;
    for (int i = 0; i < n; i++)
        out[i] = &snapshot[i];
    return n;
}

static bool thread_alive(int pid)
{
    struct task *list[MAX_TASKS];
    int n = task_snapshot(list, MAX_TASKS);
    for (int i = 0; i < n; i++)
        if (list[i]->pid == pid && list[i]->kind == TASK_THREAD)
            return true;
    return false;
}

bool task_alive(int pid)
{
    return thread_alive(pid);
}

int task_lookup(const char *s)
{
    struct task *list[MAX_TASKS];
    int n = task_snapshot(list, MAX_TASKS);
    if (*s >= '0' && *s <= '9') {
        int pid = 0;
        for (; *s >= '0' && *s <= '9'; s++)
            pid = pid * 10 + (*s - '0');
        if (*s)
            return TASK_ERR_NO_SUCH;
        for (int i = 0; i < n; i++)
            if (list[i]->pid == pid)
                return pid;
        return TASK_ERR_NO_SUCH;
    }
    for (int i = 0; i < n; i++)
        if (strcmp(list[i]->name, s) == 0)
            return list[i]->pid;
    return TASK_ERR_NO_SUCH;
}

const char *task_error(int err)
{
    switch (err) {
    case TASK_ERR_NO_SUCH:    return "no such task";
    case TASK_ERR_PROTECTED:  return "that's part of the kernel and can't be stopped";
    case TASK_ERR_FULL:       return "too many tasks";
    case TASK_ERR_NOT_THREAD: return "apps can't be paused";
    default:                  return "error";
    }
}

const char *task_state_name(const struct task *t)
{
    if (t->kind == TASK_APP)
        return "app";
    if (t->pid == (int)syscall0(SYS_TASK_SELF))
        return "running";
    switch (t->state) {
    case TASK_READY:    return "ready";
    case TASK_WAITING:  return "waiting";
    case TASK_SLEEPING: return "sleeping";
    case TASK_PAUSED:   return "paused";
    default:            return "?";
    }
}

/*
 * writes out the task list the way ps shows it: pid, which side it belongs to
 * (the kernel or craftos), state, cpu use, time used, name and whatever
 * status line the task keeps for itself. apps don't have cpu numbers of their
 * own, since they run inside the desktop.
 */
int task_describe(char *buf, int size)
{
    struct task *list[MAX_TASKS];
    int n = task_snapshot(list, MAX_TASKS);
    uint32_t hz = timer_hz();

    int len = ksnprintf(buf, size, "  PID  SIDE    STATE     CPU   TIME  NAME        INFO\n");
    for (int i = 0; i < n && len < size; i++) {
        struct task *t = list[i];
        const char *side = t->user ? "craftos" : "kernel";
        if (t->kind == TASK_APP) {
            len += ksnprintf(buf + len, size - len, "%5d  %-7s %-8s    -      -  %-10s  %s\n",
                             t->pid, side, task_state_name(t), t->name, t->info);
        } else {
            uint32_t secs = t->ticks / hz;
            len += ksnprintf(buf + len, size - len, "%5d  %-7s %-8s %3u%%  %2u:%02u  %-10s  %s\n",
                             t->pid, side, task_state_name(t), t->cpu_percent,
                             secs / 60, secs % 60, t->name, t->info);
        }
    }
    return len < size ? len : size - 1;
}

void task_rename(int pid, const char *name)
{
    syscall2(SYS_TASK_RENAME, pid, (uint32_t)name);
}

void task_set_info(const char *fmt, ...)
{
    char info[48];
    va_list ap;
    va_start(ap, fmt);
    kvsnprintf(info, sizeof(info), fmt, ap);
    va_end(ap);
    syscall1(SYS_TASK_SET_INFO, (uint32_t)info);
}

/* ---- threads ---- */

/*
 * every craftos thread gets a 64 kib stack from craftos's own heap. we keep
 * a note of whose is whose, and whenever a new thread starts, any stack whose
 * thread has ended since gets handed back first.
 */

#define THREAD_STACK 65536

static struct {
    int pid;
    void *stack;
} stacks[MAX_TASKS];

static void reap_stacks(void)
{
    for (int i = 0; i < MAX_TASKS; i++) {
        if (stacks[i].stack && !thread_alive(stacks[i].pid)) {
            kfree(stacks[i].stack);
            stacks[i].stack = 0;
        }
    }
}

/*
 * where every new thread starts. the kernel drops it here in ring 3, with
 * the real entry point waiting on its stack as the argument; when entry
 * returns, the thread tells the kernel it's finished.
 */
static void thread_start(void (*entry)(void))
{
    entry();
    for (;;)
        syscall0(SYS_THREAD_EXIT);
}

/*
 * makes the stack look as if thread_start had just been called with entry
 * as its argument: a pretend return address, then entry. the stack pointer
 * ends up 4 bytes short of a 16 byte boundary, which is how gcc expects a
 * function to find it.
 */
int task_spawn(const char *name, void (*entry)(void))
{
    uint32_t flags = irq_save();
    reap_stacks();
    int slot = -1;
    for (int i = 0; i < MAX_TASKS && slot < 0; i++)
        if (!stacks[i].stack)
            slot = i;
    uint8_t *stack = slot < 0 ? 0 : kmalloc(THREAD_STACK);
    irq_restore(flags);
    if (!stack)
        return TASK_ERR_FULL;

    uint32_t *sp = (uint32_t *)(((uintptr_t)stack + THREAD_STACK) & ~(uintptr_t)15) - 5;
    sp[0] = 0;
    sp[1] = (uint32_t)entry;

    int pid = syscall3(SYS_THREAD_SPAWN, (uint32_t)name, (uint32_t)thread_start, (uint32_t)sp);
    if (pid < 0) {
        kfree(stack);
        return pid;
    }
    stacks[slot].pid = pid;
    stacks[slot].stack = stack;
    return pid;
}

/* ---- apps ---- */

static struct {
    int pid;
    void (*close)(void *ctx);
    void *ctx;
} apps[MAX_TASKS];

int task_add_app(const char *name, void (*close)(void *ctx), void *ctx)
{
    int pid = syscall1(SYS_TASK_ADD_APP, (uint32_t)name);
    if (pid < 0)
        return pid;
    for (int i = 0; i < MAX_TASKS; i++) {
        if (!apps[i].pid) {
            apps[i].pid = pid;
            apps[i].close = close;
            apps[i].ctx = ctx;
            break;
        }
    }
    return pid;
}

void task_remove(int pid)
{
    for (int i = 0; i < MAX_TASKS; i++)
        if (apps[i].pid == pid)
            apps[i].pid = 0;
    syscall1(SYS_TASK_REMOVE, pid);
}

/* closing an app means closing its window, which takes it off both lists. */
static bool close_app(int pid)
{
    for (int i = 0; i < MAX_TASKS; i++) {
        if (apps[i].pid == pid) {
            apps[i].close(apps[i].ctx);
            task_remove(pid);
            return true;
        }
    }
    return false;
}

/* ---- kill, pause, resume ---- */

int task_kill(int pid)
{
    if (close_app(pid))
        return 0;
    if (task_is_system(pid))
        return TASK_ERR_PROTECTED;
    return syscall2(SYS_TASK_KILL, pid, 0);
}

int task_kill_anyway(int pid)
{
    if (close_app(pid))
        return 0;
    return syscall2(SYS_TASK_KILL, pid, 1);
}

int task_pause(int pid)
{
    if (task_is_system(pid))
        return TASK_ERR_PROTECTED;
    return syscall2(SYS_TASK_PAUSE, pid, 1);
}

int task_resume(int pid)
{
    return syscall2(SYS_TASK_PAUSE, pid, 0);
}

/* ---- giving up the cpu ---- */

void task_yield(void)
{
    syscall0(SYS_YIELD);
}

void task_wait(void)
{
    syscall0(SYS_WAIT);
}

void task_sleep(uint32_t ticks)
{
    syscall1(SYS_SLEEP, ticks);
}
