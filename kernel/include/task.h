#pragma once
#include <abi.h>
#include <stdbool.h>
#include <stdint.h>

/*
 * tasks: everything that shows up in ps and the task manager.
 *
 * most of them are threads. each one has its own kernel stack, and the timer
 * swaps between the ones that are ready 100 times a second, taking turns
 * (preemptive round robin). pid 0 is the idle thread, which only gets a turn
 * when nobody else can go, and just rests the cpu until the next interrupt.
 * pid 1 is the kernel's own thread: it starts craftos, then keeps an eye on it
 * and starts it again if it ever falls over.
 *
 * craftos's threads are user threads: they run in ring 3, on a stack in
 * craftos's own memory, and only come down into the kernel for system calls
 * and interrupts. the kernel stack is what they use while they're down here.
 *
 * desktop apps are tasks too, but not threads: they all run inside craftos's
 * desktop thread, and they're only listed so you can see them. craftos keeps
 * track of how to close them itself.
 */

#define TASK_YIELD_VECTOR 48

struct task {
    TASK_PUBLIC_FIELDS

    /*
     * for threads: the saved stack, when to wake up, and how much cpu they've
     * used in the current second
     */
    uint32_t esp;
    uint32_t wake_tick;
    uint32_t window_ticks;
    void (*entry)(void);

    /*
     * how many times a user thread has asked not to be swapped out right
     * now. while it's above 0, the timer leaves it running.
     */
    int no_preempt;
};

void tasks_init(void);

/* a kernel thread, running entry in ring 0. */
int task_spawn(const char *name, void (*entry)(void));

/*
 * a craftos thread, starting at eip in ring 3 with its stack at esp (which
 * craftos has already set up).
 */
int task_spawn_user(const char *name, uint32_t eip, uint32_t esp);

int task_add_app(const char *name);
void task_remove(int pid);

/*
 * task_kill won't touch the kernel's own tasks (pid 0 and 1). task_kill_anyway
 * will: it's for after the user has been warned and said yes anyway. killing
 * pid 1 panics the kernel; killing pid 0 leaves the cpu spinning whenever it
 * has nothing to do.
 */
bool task_is_kernel(int pid);
int task_kill(int pid);
int task_kill_anyway(int pid);
int task_pause(int pid);
int task_resume(int pid);

/* ends every craftos thread and app at once, for when craftos stops. */
void task_kill_user(void);

/* whether craftos still has any threads at all. */
bool task_user_alive(void);

struct task *task_by_pid(int pid);
struct task *task_current(void);
void task_rename(int pid, const char *name);

/* fills out[] with the tasks in pid order, and says how many there were. */
int task_snapshot(struct task **out, int max);

/*
 * ways to give up the cpu. task_wait sleeps until the next interrupt of any
 * kind (a key, the mouse, the timer), which is what the shell and the desktop
 * do while they wait for something to happen. task_sleep sleeps for a set
 * number of ticks.
 */
void task_yield(void);
void task_wait(void);
void task_sleep(uint32_t ticks);

/*
 * the calling thread is done. for a user thread that came down through a
 * system call (or crashed), this never comes back.
 */
void task_exit(void) __attribute__((noreturn));

/* these get called from interrupt_handler. */
uint32_t task_schedule(uint32_t esp, bool tick);
void task_wake_waiting(void);
