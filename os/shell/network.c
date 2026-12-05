#include "commands.h"

/*
 * the network commands.
 */

/* ---- network ---- */

/*
 * network commands have to wait on the network, which would freeze the
 * desktop if the terminal ran them on its own thread. so in the desktop they
 * run as a background job, in a task of their own. the shell gets marked busy
 * (so the terminal holds back its prompt and ignores typing), and when the
 * job's done, it prints the prompt itself. on the text screen they just run
 * normally.
 */

static struct {
    struct shell *sh;
    cmd_fn fn;
    char line[SHELL_LINE_MAX + 1];
    char *argv[8];
    int argc;
} job;

static void job_main(void)
{
    job.fn(job.sh, job.argc, job.argv, "");
    job.sh->job_pid = 0;
    job.sh->busy = false;
    shell_prompt(job.sh);
    gui_poke();
}

/*
 * runs a slow command. on the text screen it just runs. in the desktop, it
 * copies the arguments, marks the shell busy, and starts the command in a
 * task of its own, which prints the prompt again when it's done.
 */
static void run_slow(struct shell *sh, const char *name, cmd_fn fn, int argc, char **argv)
{
    if (!sh->in_desktop) {
        fn(sh, argc, argv, "");
        return;
    }

    /*
     * the arguments point into the line being typed, so the job keeps a copy
     * of its own
     */
    int len = 0;
    job.argc = 0;
    for (int i = 0; i < argc && i < 8; i++) {
        int n = strlen(argv[i]);
        if (len + n + 1 > SHELL_LINE_MAX)
            break;
        memcpy(job.line + len, argv[i], n + 1);
        job.argv[job.argc++] = job.line + len;
        len += n + 1;
    }
    job.sh = sh;
    job.fn = fn;
    sh->busy = true;
    int pid = task_spawn(name, job_main);
    if (pid < 0) {
        sh->busy = false;
        sh_shprintf(sh, "%s: %s\n", name, task_error(pid));
    } else {
        sh->job_pid = pid;
    }
}

/*
 * AI Contribution (Bug Fix): a job only lets go of busy when it finishes, so
 * killing it (from the task manager, or with kill) used to leave the terminal
 * ignoring every key until a reboot. the terminal calls this as it draws and
 * as keys come in, and once the job's thread is gone, it tidies up after it.
 */
void shell_check_job(struct shell *sh)
{
    if (!sh->busy || sh->job_pid <= 0 || task_alive(sh->job_pid))
        return;
    sh->job_pid = 0;
    sh->busy = false;
    sh_shprintf(sh, "\n[stopped]\n");
    shell_prompt(sh);
}

static bool net_ready(struct shell *sh, const char *cmd)
{
    if (!net.card) {
        sh_shprintf(sh, "%s: %s\n", cmd, net_error(NET_ERR_NO_CARD));
        return false;
    }
    return true;
}

void cmd_ifconfig(struct shell *sh, int argc, char **argv, char *rest)
{
    (void)argc, (void)argv, (void)rest;
    static char buf[512];
    net_describe(buf, sizeof(buf));
    sh_shprintf(sh, "%s", buf);
}

static void do_dhcp(struct shell *sh, int argc, char **argv, char *rest)
{
    (void)argc, (void)argv, (void)rest;
    sh_shprintf(sh, "Asking the network for an address...\n");
    if (!net_dhcp()) {
        sh_shprintf(sh, "dhcp: no answer from a dhcp server\n");
        return;
    }
    char ip[16], gw[16];
    net_format_ip(net.ip, ip);
    net_format_ip(net.gateway, gw);
    sh_shprintf(sh, "Got %s, gateway %s\n", ip, gw);
}

void cmd_dhcp(struct shell *sh, int argc, char **argv, char *rest)
{
    (void)rest;
    if (net_ready(sh, "dhcp"))
        run_slow(sh, "dhcp", do_dhcp, argc, argv);
}

/*
 * ping: looks the name up, then sends count pings (4 unless you say),
 * printing how long each reply took, or that it timed out, and a summary at
 * the end.
 */
static void do_ping(struct shell *sh, int argc, char **argv, char *rest)
{
    (void)rest;
    int count = 4;
    if (argc > 2) {
        count = 0;
        for (const char *p = argv[2]; *p >= '0' && *p <= '9'; p++)
            count = count * 10 + (*p - '0');
        if (count <= 0 || count > 100)
            count = 4;
    }
    uint32_t ip;
    int err = net_resolve(argv[1], &ip);
    if (err < 0) {
        sh_shprintf(sh, "ping: %s: %s\n", argv[1], net_error(err));
        return;
    }
    char addr[16];
    net_format_ip(ip, addr);
    sh_shprintf(sh, "PING %s (%s)\n", argv[1], addr);

    int got = 0;
    uint32_t ms_per_tick = 1000 / timer_hz();
    for (int i = 0; i < count; i++) {
        uint32_t start = timer_ticks();
        int rtt = net_ping(ip, i + 1, 2 * timer_hz());
        if (rtt >= 0) {
            got++;
            sh_shprintf(sh, "reply from %s: seq=%d time=%u ms\n", addr, i + 1, rtt * ms_per_tick);
        } else {
            sh_shprintf(sh, "seq=%d: %s\n", i + 1, net_error(rtt));
        }
        gui_poke();
        while (i + 1 < count && timer_ticks() - start < timer_hz())
            task_sleep(1);
    }
    sh_shprintf(sh, "%d sent, %d received\n", count, got);
}

void cmd_ping(struct shell *sh, int argc, char **argv, char *rest)
{
    (void)rest;
    if (argc < 2) {
        sh_shprintf(sh, "usage: ping HOST [COUNT]\n");
        return;
    }
    if (net_ready(sh, "ping"))
        run_slow(sh, "ping", do_ping, argc, argv);
}

static void do_host(struct shell *sh, int argc, char **argv, char *rest)
{
    (void)argc, (void)rest;
    uint32_t ip;
    int err = net_resolve(argv[1], &ip);
    if (err < 0) {
        sh_shprintf(sh, "host: %s: %s\n", argv[1], net_error(err));
        return;
    }
    char addr[16];
    net_format_ip(ip, addr);
    sh_shprintf(sh, "%s has address %s\n", argv[1], addr);
}

void cmd_host(struct shell *sh, int argc, char **argv, char *rest)
{
    (void)rest;
    if (argc < 2) {
        sh_shprintf(sh, "usage: host NAME\n");
        return;
    }
    if (net_ready(sh, "host"))
        run_slow(sh, "host", do_host, argc, argv);
}

static struct shell *wget_sh;

static void wget_progress(const char *msg)
{
    (void)msg;
    gui_poke();
}

/*
 * the file gets named after the last part of the url, or index.html for a
 * folder.
 */
static void do_wget(struct shell *sh, int argc, char **argv, char *rest)
{
    (void)rest;
    wget_sh = sh;
    char url[URL_MAX];
    if (strstr(argv[1], "://"))
        strlcpy(url, argv[1], sizeof(url));
    else
        ksnprintf(url, sizeof(url), "http://%s", argv[1]);     /* plain http, since there's no https here */

    sh_shprintf(sh, "Fetching %s\n", url);
    static struct http_result res;
    /*
     * AI Contribution (Bug Fix): if the last wget was killed before it got to
     * http_free, its body is still in here, so let go of it first
     */
    http_free(&res);
    int err = http_get(url, &res, wget_progress);
    if (err < 0) {
        sh_shprintf(sh, "wget: %s\n", res.error);
        return;
    }

    char name[FS_NAME_MAX];
    if (argc > 2) {
        strlcpy(name, argv[2], sizeof(name));
    } else {
        struct url u;
        url_parse(res.final_url, &u);
        char *q = strchr(u.path, '?');
        if (q)
            *q = '\0';
        const char *last = strrchr(u.path, '/');
        last = last ? last + 1 : u.path;
        strlcpy(name, *last ? last : "index.html", sizeof(name));
    }

    int n = fs_resolve(sh->cwd, name);
    if (n < 0)
        n = fs_create(sh->cwd, name, false);
    if (n < 0) {
        sh_fail(sh, "wget", name, n);
    } else {
        /*
         * AI Contribution (Bug Fix): fs_write doesn't cut big writes short any
         * more, so wget keeps the first 1 mib itself, the way it always did
         */
        int werr = fs_write(n, res.body, res.len < FS_BIG_MAX ? res.len : FS_BIG_MAX, false);
        if (werr < 0)
            sh_fail(sh, "wget", name, werr);
        else
            sh_shprintf(sh, "HTTP %d, saved %d bytes to %s%s\n", res.status, res.len, name,
                     res.len >= FS_BIG_MAX ? " (cut off at the 1 MiB file limit)" : "");
    }
    http_free(&res);
}

void cmd_wget(struct shell *sh, int argc, char **argv, char *rest)
{
    (void)rest;
    if (argc < 2) {
        sh_shprintf(sh, "usage: wget URL [FILE]\n");
        return;
    }
    if (net_ready(sh, "wget"))
        run_slow(sh, "wget", do_wget, argc, argv);
}

void cmd_trash(struct shell *sh, int argc, char **argv, char *rest)
{
    (void)rest;
    if (argc < 2) {
        sh_shprintf(sh, "usage: trash PATH...  (empty it with 'trash --empty')\n");
        return;
    }
    if (!strcmp(argv[1], "--empty")) {
        int n = trash_empty();
        sh_shprintf(sh, "Emptied the Recycle Bin (%d item%s)\n", n, n == 1 ? "" : "s");
        return;
    }
    for (int i = 1; i < argc; i++) {
        int n = fs_resolve(sh->cwd, argv[i]);
        int err = n < 0 ? n : trash_put(n);
        if (err < 0)
            sh_fail(sh, "trash", argv[i], err);
    }
}
