#pragma once

#include <apps.h>
#include <console.h>
#include <cpu.h>
#include <fs.h>
#include <gui.h>
#include <heap.h>
#include <http.h>
#include <io.h>
#include <net.h>
#include <programs.h>
#include <shell.h>
#include <stdarg.h>
#include <string.h>
#include <task.h>
#include <trash.h>
#include <version.h>

/*
 * the shell finds its commands through /bin. each command is a read-only file
 * in there holding its usage line, and the shell will only run a command
 * whose file actually exists. most commands are built right into the shell,
 * and the rest are programs, which start up as background tasks.
 *
 * a few commands need the desktop (edit, files, taskman) and a few only make
 * sense outside it (sleep would freeze it), and they say so instead of doing
 * anything odd.
 */

#define USER "crafter"

/*
 * every command gets the usual argc and argv, plus rest: the raw text after
 * the command's name, for echo, which needs the spacing kept just as it was
 * typed.
 */
typedef void (*cmd_fn)(struct shell *sh, int argc, char **argv, char *rest);

/* shell.c */
void sh_shprintf(struct shell *sh, const char *fmt, ...);
void sh_fail(struct shell *sh, const char *cmd, const char *what, int err);
bool sh_needs_desktop(struct shell *sh, const char *cmd);
char *sh_trim(char *s);
void sh_set_cwd(struct shell *sh, int n);
void sh_hostname(char *buf, int size);
void shell_prompt(struct shell *sh);

/* files.c */
void cmd_ls(struct shell *sh, int argc, char **argv, char *rest);
void cmd_cd(struct shell *sh, int argc, char **argv, char *rest);
void cmd_pwd(struct shell *sh, int argc, char **argv, char *rest);
void cmd_cat(struct shell *sh, int argc, char **argv, char *rest);
void cmd_echo(struct shell *sh, int argc, char **argv, char *rest);
void cmd_mkdir(struct shell *sh, int argc, char **argv, char *rest);
void cmd_touch(struct shell *sh, int argc, char **argv, char *rest);
void cmd_rm(struct shell *sh, int argc, char **argv, char *rest);
void cmd_mv(struct shell *sh, int argc, char **argv, char *rest);

/* desktop.c */
void cmd_edit(struct shell *sh, int argc, char **argv, char *rest);
void cmd_files(struct shell *sh, int argc, char **argv, char *rest);
void cmd_view(struct shell *sh, int argc, char **argv, char *rest);
void cmd_paint(struct shell *sh, int argc, char **argv, char *rest);
void cmd_mines(struct shell *sh, int argc, char **argv, char *rest);
void cmd_solitaire(struct shell *sh, int argc, char **argv, char *rest);
void cmd_tetris(struct shell *sh, int argc, char **argv, char *rest);
void cmd_snake(struct shell *sh, int argc, char **argv, char *rest);
void cmd_calc(struct shell *sh, int argc, char **argv, char *rest);
void cmd_taskman(struct shell *sh, int argc, char **argv, char *rest);
void cmd_ui(struct shell *sh, int argc, char **argv, char *rest);
void cmd_exit(struct shell *sh, int argc, char **argv, char *rest);

/* tasks.c */
void cmd_ps(struct shell *sh, int argc, char **argv, char *rest);
void cmd_kill(struct shell *sh, int argc, char **argv, char *rest);
void cmd_pause(struct shell *sh, int argc, char **argv, char *rest);
void cmd_resume(struct shell *sh, int argc, char **argv, char *rest);
void cmd_sleep(struct shell *sh, int argc, char **argv, char *rest);

/* system.c */
void cmd_clear(struct shell *sh, int argc, char **argv, char *rest);
void cmd_uname(struct shell *sh, int argc, char **argv, char *rest);
void cmd_whoami(struct shell *sh, int argc, char **argv, char *rest);
void cmd_hostname(struct shell *sh, int argc, char **argv, char *rest);
void cmd_date(struct shell *sh, int argc, char **argv, char *rest);
void cmd_uptime(struct shell *sh, int argc, char **argv, char *rest);
void cmd_free(struct shell *sh, int argc, char **argv, char *rest);
void cmd_crash(struct shell *sh, int argc, char **argv, char *rest);
void cmd_reboot(struct shell *sh, int argc, char **argv, char *rest);
void cmd_shutdown(struct shell *sh, int argc, char **argv, char *rest);

/* network.c */
void cmd_ifconfig(struct shell *sh, int argc, char **argv, char *rest);
void cmd_dhcp(struct shell *sh, int argc, char **argv, char *rest);
void cmd_ping(struct shell *sh, int argc, char **argv, char *rest);
void cmd_host(struct shell *sh, int argc, char **argv, char *rest);
void cmd_wget(struct shell *sh, int argc, char **argv, char *rest);
void cmd_trash(struct shell *sh, int argc, char **argv, char *rest);
