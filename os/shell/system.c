#include "commands.h"

/*
 * the commands about the system: memory, time, the version and so on.
 */

/* ---- system ---- */

void cmd_clear(struct shell *sh, int argc, char **argv, char *rest)
{
    (void)argc, (void)argv, (void)rest;
    sh->clear();
}

void cmd_uname(struct shell *sh, int argc, char **argv, char *rest)
{
    (void)argc, (void)argv, (void)rest;
    char host[32];
    sh_hostname(host, sizeof(host));
    sh_shprintf(sh, "%s %s %s (%s) i686\n", OS_NAME, host, OS_VERSION, KERNEL_NAME);
}

void cmd_whoami(struct shell *sh, int argc, char **argv, char *rest)
{
    (void)argc, (void)argv, (void)rest;
    sh_shprintf(sh, "%s\n", USER);
}

/*
 * given a name, it writes it to /etc/hostname, and the prompt picks it up
 * straight away.
 */
void cmd_hostname(struct shell *sh, int argc, char **argv, char *rest)
{
    (void)rest;
    char host[32];
    if (argc < 2) {
        sh_hostname(host, sizeof(host));
        sh_shprintf(sh, "%s\n", host);
        return;
    }
    int n = fs_resolve(FS_ROOT, "/etc/hostname");
    if (n < 0)
        n = fs_create(FS_ROOT, "/etc/hostname", false);
    ksnprintf(host, sizeof(host), "%s\n", argv[1]);
    int err = n < 0 ? n : fs_write(n, host, strlen(host), false);
    if (err < 0)
        sh_fail(sh, "hostname", "/etc/hostname", err);
}

void cmd_date(struct shell *sh, int argc, char **argv, char *rest)
{
    (void)argc, (void)argv, (void)rest;
    int y, mo, d, h, mi, s;
    rtc_date(&y, &mo, &d);
    rtc_time(&h, &mi, &s);
    sh_shprintf(sh, "%04u-%02u-%02u %02u:%02u:%02u\n", y, mo, d, h, mi, s);
}

void cmd_uptime(struct shell *sh, int argc, char **argv, char *rest)
{
    (void)argc, (void)argv, (void)rest;
    uint32_t up = timer_ticks() / timer_hz();
    sh_shprintf(sh, "up %u:%02u:%02u\n", up / 3600, up / 60 % 60, up % 60);
}

void cmd_free(struct shell *sh, int argc, char **argv, char *rest)
{
    (void)argc, (void)argv, (void)rest;
    int used = 0;
    for (int i = 0; i < FS_MAX_NODES; i++)
        used += fs_node(i)->used;
    sh_shprintf(sh, "memory:   %u MiB\n", system_mem_kib() / 1024);
    sh_shprintf(sh, "ram disk: %d of %d entries used\n", used, FS_MAX_NODES);
}

/*
 * gcc turns a plain `1 / x` into a comparison that never faults, so the
 * divide instruction gets written out by hand.
 */
/*
 * crashes craftos on purpose, to show that the kernel doesn't go down with
 * it: the kernel catches the fault, says what happened, and starts craftos
 * again. plain `crash` divides by zero; `crash kernel` tries to write over
 * the kernel's memory, which paging won't allow from ring 3.
 */
void cmd_crash(struct shell *sh, int argc, char **argv, char *rest)
{
    (void)sh, (void)rest;
    if (argc > 1 && strcmp(argv[1], "kernel") == 0)
        *(volatile uint32_t *)0x00100000 = 0;
    __asm__ volatile("xor %%ecx, %%ecx; div %%ecx" : : : "eax", "ecx", "edx");
}

void cmd_reboot(struct shell *sh, int argc, char **argv, char *rest)
{
    (void)sh, (void)argc, (void)argv, (void)rest;
    machine_reboot();
}

void cmd_shutdown(struct shell *sh, int argc, char **argv, char *rest)
{
    (void)argc, (void)argv, (void)rest;
    if (sh->in_desktop)
        gui_shut_down();
    sh_shprintf(sh, "Shutting down...\n");
    machine_poweroff();
    sh_shprintf(sh, "CraftOS has shut down. You can turn off your computer now.\n");
    halt_forever();
}
