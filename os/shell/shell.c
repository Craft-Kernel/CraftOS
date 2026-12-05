#include "commands.h"

/*
 * the shell itself: the current folder, the prompt, the list of every
 * command, and running a line.
 */

static void cmd_help(struct shell *sh, int argc, char **argv, char *rest);

void sh_shprintf(struct shell *sh, const char *fmt, ...)
{
    char buf[512];
    va_list ap;
    va_start(ap, fmt);
    int len = kvsnprintf(buf, sizeof(buf), fmt, ap);
    va_end(ap);
    sh->write(buf, len < (int)sizeof(buf) ? len : (int)sizeof(buf) - 1);
}

void sh_fail(struct shell *sh, const char *cmd, const char *what, int err)
{
    sh_shprintf(sh, "%s: %s: %s\n", cmd, what, fs_error(err));
}

bool sh_needs_desktop(struct shell *sh, const char *cmd)
{
    if (sh->in_desktop)
        return false;
    sh_shprintf(sh, "%s: this needs the desktop. Type 'ui' to start it.\n", cmd);
    return true;
}

char *sh_trim(char *s)
{
    while (*s == ' ')
        s++;
    char *end = s + strlen(s);
    while (end > s && end[-1] == ' ')
        *--end = '\0';
    return s;
}

/* ---- the current folder and the prompt ---- */

void sh_set_cwd(struct shell *sh, int n)
{
    sh->cwd = n;
    sh->cwd_id = fs_node(n)->id;
}

/*
 * if something deleted the folder we're in, fall back to the home folder, or
 * the root.
 */
static void check_cwd(struct shell *sh)
{
    if (fs_alive(sh->cwd, sh->cwd_id))
        return;
    int home = fs_resolve(FS_ROOT, FS_HOME);
    sh_set_cwd(sh, home >= 0 ? home : FS_ROOT);
}

/* the first line of /etc/hostname, so editing that file renames the machine. */
void sh_hostname(char *buf, int size)
{
    char text[64];
    int n = fs_resolve(FS_ROOT, "/etc/hostname");
    int len = n >= 0 ? fs_read(n, text, sizeof(text)) : 0;
    int i = 0;
    while (i < len && i < size - 1 && text[i] != '\n')
        i++;
    if (i == 0) {
        strlcpy(buf, "craftbox", size);
        return;
    }
    memcpy(buf, text, i);
    buf[i] = '\0';
}

void shell_prompt(struct shell *sh)
{
    char path[128], host[32];
    check_cwd(sh);
    fs_short_path(sh->cwd, path, sizeof(path));
    sh_hostname(host, sizeof(host));
    sh_shprintf(sh, "%s@%s:%s$ ", USER, host, path);
}

static const struct {
    const char *name;
    const char *usage;
    cmd_fn fn;
} commands[] = {
    { "cat", "cat FILE...  print files", cmd_cat },
    { "cd", "cd [PATH]  change folder (default ~)", cmd_cd },
    { "clear", "clear  clear the screen", cmd_clear },
    { "crash", "crash [kernel]  crash CraftOS on purpose (the kernel starts it again)", cmd_crash },
    { "date", "date  the current date and time", cmd_date },
    { "dhcp", "dhcp  ask the network for an address again", cmd_dhcp },
    { "echo", "echo TEXT [> FILE | >> FILE]  print or write text", cmd_echo },
    { "edit", "edit FILE  open a file in Notepad (desktop)", cmd_edit },
    { "exit", "exit  close the terminal window (desktop)", cmd_exit },
    { "files", "files [PATH]  open Craft Explorer, the file manager (desktop)", cmd_files },
    { "free", "free  memory and ram disk use", cmd_free },
    { "help", "help  list the commands in /bin", cmd_help },
    { "host", "host NAME  look up a name's address (dns)", cmd_host },
    { "hostname", "hostname [NAME]  show or set the machine name", cmd_hostname },
    { "ifconfig", "ifconfig  network card and address", cmd_ifconfig },
    { "kill", "kill PID|NAME...  end tasks", cmd_kill },
    { "ls", "ls [PATH]  list a folder", cmd_ls },
    { "mines", "mines  play minesweeper (desktop)", cmd_mines },
    { "calc", "calc  open the calculator (desktop)", cmd_calc },
    { "mkdir", "mkdir NAME...  make folders", cmd_mkdir },
    { "mv", "mv FROM TO  move or rename", cmd_mv },
    { "paint", "paint  open the paint program (desktop)", cmd_paint },
    { "pause", "pause PID|NAME...  stop tasks from running for now", cmd_pause },
    { "ping", "ping HOST [COUNT]  check that a machine answers", cmd_ping },
    { "ps", "ps  list tasks", cmd_ps },
    { "pwd", "pwd  show the current folder", cmd_pwd },
    { "reboot", "reboot  restart the machine", cmd_reboot },
    { "resume", "resume PID|NAME...  let paused tasks run again", cmd_resume },
    { "rm", "rm PATH...  delete files or empty folders", cmd_rm },
    { "shutdown", "shutdown  turn the machine off", cmd_shutdown },
    { "sleep", "sleep SECONDS  wait (text mode)", cmd_sleep },
    { "snake", "snake  play snake (desktop)", cmd_snake },
    { "solitaire", "solitaire  play solitaire (desktop)", cmd_solitaire },
    { "tetris", "tetris  play tetris (desktop)", cmd_tetris },
    { "taskman", "taskman  open the task manager (desktop)", cmd_taskman },
    { "touch", "touch NAME...  make empty files", cmd_touch },
    { "trash", "trash PATH...  move to the Recycle Bin (--empty empties it)", cmd_trash },
    { "ui", "ui [exit]  start the desktop, or leave it", cmd_ui },
    { "uname", "uname  system name and version", cmd_uname },
    { "uptime", "uptime  time since boot", cmd_uptime },
    { "view", "view IMAGE  open an image in the image viewer (desktop)", cmd_view },
    { "wget", "wget URL [FILE]  save an http:// page to a file", cmd_wget },
    { "whoami", "whoami  your user name", cmd_whoami },
};

#define CMD_COUNT ((int)(sizeof(commands) / sizeof(commands[0])))

/* help reads /bin rather than the table, so it lists what's really there. */
static void cmd_help(struct shell *sh, int argc, char **argv, char *rest)
{
    (void)argc, (void)argv, (void)rest;
    static char usage[256];
    int bin = fs_resolve(FS_ROOT, "/bin");
    int children[FS_MAX_NODES];
    int count = bin < 0 ? 0 : fs_list(bin, children, FS_MAX_NODES);

    for (int i = 0; i < count; i++) {
        int len = fs_read(children[i], usage, sizeof(usage));
        if (len > 0 && usage[len - 1] == '\n')
            usage[len - 1] = '\0';
        sh_shprintf(sh, "  %s\n", usage);
    }
}

void shell_install(void)
{
    char path[32], usage[96];
    for (int i = 0; i < CMD_COUNT; i++) {
        ksnprintf(path, sizeof(path), "/bin/%s", commands[i].name);
        ksnprintf(usage, sizeof(usage), "%s\n", commands[i].usage);
        fs_add_file(path, usage, true);
    }
    for (int i = 0; i < program_count; i++) {
        ksnprintf(path, sizeof(path), "/bin/%s", programs[i].name);
        ksnprintf(usage, sizeof(usage), "%s\n", programs[i].usage);
        fs_add_file(path, usage, true);
    }
}

/*
 * the name of the /bin file a command word points at, or null if there isn't
 * one. a path like /bin/ls works too, as long as it really points into /bin.
 */
static const char *find_in_bin(struct shell *sh, const char *word)
{
    char path[64];
    if (strchr(word, '/'))
        strlcpy(path, word, sizeof(path));
    else
        ksnprintf(path, sizeof(path), "/bin/%s", word);

    int n = fs_resolve(sh->cwd, path);
    int bin = fs_resolve(FS_ROOT, "/bin");
    if (n < 0 || bin < 0 || fs_node(n)->is_dir || fs_node(n)->parent != bin)
        return 0;
    return fs_node(n)->name;
}

/*
 * runs one line: splits it into words in place (keeping a copy for the raw
 * rest of the line), finds the command in /bin, and runs it.
 */
void shell_run(struct shell *sh, char *line)
{
    char raw[SHELL_LINE_MAX + 1];
    strlcpy(raw, line, sizeof(raw));
    shell_history_add(raw);

    char *argv[8];
    int argc = 0;
    for (char *p = line; *p && argc < 8;) {
        while (*p == ' ')
            p++;
        if (!*p)
            break;
        argv[argc++] = p;
        while (*p && *p != ' ')
            p++;
        if (*p)
            *p++ = '\0';
    }
    if (!argc)
        return;

    char *rest = raw;
    while (*rest == ' ')
        rest++;
    while (*rest && *rest != ' ')
        rest++;
    while (*rest == ' ')
        rest++;

    check_cwd(sh);
    const char *name = find_in_bin(sh, argv[0]);
    if (!name) {
        sh_shprintf(sh, "%s: command not found (try 'help')\n", argv[0]);
        return;
    }

    for (int i = 0; i < CMD_COUNT; i++) {
        if (strcmp(name, commands[i].name) == 0) {
            commands[i].fn(sh, argc, argv, rest);
            return;
        }
    }

    const struct program *prog = program_find(name);
    if (prog) {
        int pid = task_spawn(prog->name, prog->main);
        if (pid < 0)
            sh_shprintf(sh, "%s: %s\n", name, task_error(pid));
        else
            sh_shprintf(sh, "[%d] %s started in the background. 'kill %d' stops it.\n", pid, name, pid);
    }
}

void shell_start(struct shell *sh)
{
    int home = fs_resolve(FS_ROOT, FS_HOME);
    sh_set_cwd(sh, home >= 0 ? home : FS_ROOT);

    static char motd[512];
    int n = fs_resolve(FS_ROOT, "/etc/motd");
    int len = n >= 0 ? fs_read(n, motd, sizeof(motd)) : 0;
    if (len > 0) {
        sh->write(motd, len);
        sh->write("\n", 1);
    }
}
