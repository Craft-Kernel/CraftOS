#pragma once
#include <abi.h>
#include <stdbool.h>
#include <stdint.h>

/*
 * tasks: everything that shows up in ps and the task manager. the kernel
 * keeps the real list and does the actual scheduling; craftos asks it for
 * things through system calls (os/system/tasks.c).
 *
 * craftos's own threads run in ring 3, and the first one, which runs the
 * shell and the desktop, is craftos's main thread: if it ends, craftos stops
 * and the kernel starts it again. the kernel has threads of its own too (the
 * idle thread, pid 0, and the kernel's thread, pid 1), and craftos can look at
 * those but never stop them.
 *
 * desktop apps are tasks too, but not threads: they all run inside the
 * desktop's thread, and they're only listed so you can see them. killing one
 * closes its window, which craftos does itself, since only it knows how.
 */

struct task {
    TASK_PUBLIC_FIELDS
};

/* called once at startup, from craftos's main thread. */
void tasks_init(void);

int task_spawn(const char *name, void (*entry)(void));
int task_add_app(const char *name, void (*close)(void *ctx), void *ctx);
void task_remove(int pid);

/*
 * craftos's main thread. task_kill won't touch it; task_kill_anyway will,
 * after the user has been warned and said yes anyway, and then craftos
 * restarts. the kernel's own tasks can't be stopped either way.
 */
int task_main_pid(void);
bool task_is_system(int pid);
int task_kill(int pid);
int task_kill_anyway(int pid);
int task_pause(int pid);
int task_resume(int pid);
const char *task_error(int err);

/* finds a task by its pid, or by name if what you gave it isn't a number. */
int task_lookup(const char *pid_or_name);

/* AI Contribution (Bug Fix): whether a thread with this pid is still going */
bool task_alive(int pid);

void task_rename(int pid, const char *name);

/* a short status line for the calling thread, which ps and the task manager show. */
void task_set_info(const char *fmt, ...) __attribute__((format(printf, 1, 2)));

/*
 * fills out[] with the tasks in pid order, and says how many there were. the
 * pointers stay good until the next call.
 */
int task_snapshot(struct task **out, int max);

const char *task_state_name(const struct task *t);

/* writes out the ps table, for the shell and /proc/tasks. */
int task_describe(char *buf, int size);

/*
 * ways to give up the cpu. task_wait sleeps until the next interrupt of any
 * kind (a key, the mouse, the timer), which is what the shell and the desktop
 * do while they wait for something to happen. task_sleep sleeps for a set
 * number of ticks.
 */
void task_yield(void);
void task_wait(void);
void task_sleep(uint32_t ticks);
