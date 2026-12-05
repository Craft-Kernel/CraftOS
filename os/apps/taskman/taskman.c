#include "taskman.h"

/*
 * the task manager window, and ending, pausing and carrying on tasks.
 */

int tm_selected_pid = -1;
char tm_status[64];
struct scrollbar tm_sb = { .grab = -1 };

struct window taskman_window = {
    .title = "Task Manager", .proc = "taskman", .icon = "tasks", .x = 110, .y = 50, .w = 500, .h = 320,
    .min_w = 490, .min_h = 200, .resizable = true,
    .draw = tm_draw, .key = tm_key, .click = tm_click, .drag = tm_drag, .scroll = tm_scroll,
};

const struct columns_entry tm_columns[] = {
    { "PID", 0 }, { "Name", 44 }, { "State", 144 }, { "CPU", 224 }, { "Time", 270 }, { "Info", 324 },
};

const struct buttons_entry tm_buttons[] = {
    [BTN_END] = { "End Task", 0, 80 },
    [BTN_PAUSE] = { "Pause", 84, 64 },
    [BTN_RESUME] = { "Resume", 152, 72 },
    { "spin", 290, 52 },
    { "primes", 346, 64 },
    { "ticker", 414, 64 },
};

/* ---- actions ---- */

static void act_on_selected(int (*action)(int pid), const char *done)
{
    if (tm_selected_pid < 0) {
        strlcpy(tm_status, "Select a task first.", sizeof(tm_status));
        return;
    }
    int err = action(tm_selected_pid);
    if (err < 0) {
        ksnprintf(tm_status, sizeof(tm_status), "pid %d: %s", tm_selected_pid, task_error(err));
        gui_message(ICON_FAIL, "Task Manager", tm_status);
    }
    else if (err == TASKMAN_ASKED)
        tm_status[0] = '\0';
    else
        ksnprintf(tm_status, sizeof(tm_status), "%s pid %d", done, tm_selected_pid);
}

/*
 * craftos's main thread gets the warning dialog first, since ending it stops
 * craftos itself. the pid gets passed along as the dialog's context, and only
 * a yes ever reaches kill_confirmed.
 */
static void kill_confirmed(void *ctx)
{
    int pid = (int)(intptr_t)ctx;
    int err = task_kill_anyway(pid);
    if (err < 0)
        ksnprintf(tm_status, sizeof(tm_status), "pid %d: %s", pid, task_error(err));
    else
        ksnprintf(tm_status, sizeof(tm_status), "Ended pid %d", pid);
}

int taskman_kill(int pid)
{
    if (!task_is_system(pid))
        return task_kill(pid);
    gui_confirm(ICON_WARNING, "Stop CraftOS", KERNEL_KILL_WARNING, kill_confirmed, (void *)(intptr_t)pid);
    return TASKMAN_ASKED;
}

/*
 * what each button does. end, pause and resume act on the selected task, and
 * the rest are named after a background program, which they start up (and
 * then select, so you can see it straight away).
 */
void tm_press_button(int b)
{
    if (b == BTN_END) {
        act_on_selected(taskman_kill, "Ended");
        return;
    }
    if (b == BTN_PAUSE) {
        act_on_selected(task_pause, "Paused");
        return;
    }
    if (b == BTN_RESUME) {
        act_on_selected(task_resume, "Resumed");
        return;
    }

    const struct program *prog = program_find(tm_buttons[b].label);
    int pid = prog ? task_spawn(prog->name, prog->main) : TASK_ERR_NO_SUCH;
    if (pid < 0) {
        ksnprintf(tm_status, sizeof(tm_status), "%s: %s", tm_buttons[b].label, task_error(pid));
    } else {
        tm_selected_pid = pid;
        ksnprintf(tm_status, sizeof(tm_status), "Started %s as pid %d", tm_buttons[b].label, pid);
    }
}
