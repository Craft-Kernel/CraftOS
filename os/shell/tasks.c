#include "commands.h"

/*
 * the commands for tasks: listing, starting, pausing and ending them.
 */

/* ---- tasks ---- */

void cmd_ps(struct shell *sh, int argc, char **argv, char *rest)
{
    (void)argc, (void)argv, (void)rest;
    static char buf[2048];
    int len = task_describe(buf, sizeof(buf));
    sh->write(buf, len);
}

/* kill, pause and resume all take pids or names, and they share this loop. */
static void each_task(struct shell *sh, int argc, char **argv, int (*action)(int pid), const char *done)
{
    if (argc < 2) {
        sh_shprintf(sh, "usage: %s PID|NAME...\n", argv[0]);
        return;
    }
    for (int i = 1; i < argc; i++) {
        int pid = task_lookup(argv[i]);
        int err = pid < 0 ? pid : action(pid);
        if (err < 0)
            sh_shprintf(sh, "%s: %s: %s\n", argv[0], argv[i], task_error(err));
        else
            sh_shprintf(sh, "%s pid %d\n", done, pid);
    }
}

/*
 * the text screen has no windows, so the kernel task warning becomes a y/n
 * question right there. in the desktop it's the warning dialog instead.
 */
static bool ask_yes_no(struct shell *sh)
{
    sh_shprintf(sh, "(y/n) ");
    char c;
    do
        c = keyboard_getchar();
    while (c != 'y' && c != 'Y' && c != 'n' && c != 'N' && c != '\n');
    sh_shprintf(sh, "%c\n", c == '\n' ? 'n' : c);
    return c == 'y' || c == 'Y';
}

/*
 * kill: ends each task named, by pid or by name. ordinary tasks just end. for
 * a kernel task, the desktop pops up its warning dialog, and the text screen
 * prints the warning and asks y/n first, since killing pid 1 brings the whole
 * kernel down.
 */
void cmd_kill(struct shell *sh, int argc, char **argv, char *rest)
{
    (void)rest;
    if (argc < 2) {
        sh_shprintf(sh, "usage: kill PID|NAME...\n");
        return;
    }
    for (int i = 1; i < argc; i++) {
        int pid = task_lookup(argv[i]);
        if (pid < 0) {
            sh_shprintf(sh, "kill: %s: %s\n", argv[i], task_error(pid));
            continue;
        }

        int err;
        if (!task_is_system(pid)) {
            err = task_kill(pid);
        } else if (sh->in_desktop) {
            taskman_kill(pid);
            sh_shprintf(sh, "kill: pid %d is CraftOS itself. Answer the warning to go on.\n", pid);
            continue;
        } else {
            sh_shprintf(sh, "%s ", KERNEL_KILL_WARNING);
            if (!ask_yes_no(sh)) {
                sh_shprintf(sh, "left pid %d alone\n", pid);
                continue;
            }
            err = task_kill_anyway(pid);
        }

        if (err < 0)
            sh_shprintf(sh, "kill: %s: %s\n", argv[i], task_error(err));
        else
            sh_shprintf(sh, "ended pid %d\n", pid);
    }
}

void cmd_pause(struct shell *sh, int argc, char **argv, char *rest)
{
    (void)rest;
    each_task(sh, argc, argv, task_pause, "paused");
}

void cmd_resume(struct shell *sh, int argc, char **argv, char *rest)
{
    (void)rest;
    each_task(sh, argc, argv, task_resume, "resumed");
}

/* the shell's thread sleeps, and background tasks carry on meanwhile. */
void cmd_sleep(struct shell *sh, int argc, char **argv, char *rest)
{
    (void)rest;
    if (sh->in_desktop) {
        sh_shprintf(sh, "sleep: that would freeze the desktop. It works in text mode.\n");
        return;
    }
    int secs = 0;
    for (const char *p = argc > 1 ? argv[1] : ""; *p >= '0' && *p <= '9'; p++)
        secs = secs * 10 + (*p - '0');
    if (secs <= 0) {
        sh_shprintf(sh, "usage: sleep SECONDS\n");
        return;
    }
    task_sleep(secs * timer_hz());
}
