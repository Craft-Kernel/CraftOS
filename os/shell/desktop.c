#include "commands.h"

/*
 * the commands that open desktop apps.
 */

/* ---- desktop ---- */

void cmd_edit(struct shell *sh, int argc, char **argv, char *rest)
{
    (void)rest;
    if (sh_needs_desktop(sh, "edit"))
        return;
    if (argc < 2) {
        gui_open(&notepad_window);
        return;
    }
    int n = fs_resolve(sh->cwd, argv[1]);
    if (n < 0)
        n = fs_create(sh->cwd, argv[1], false);
    if (n < 0)
        sh_fail(sh, "edit", argv[1], n);
    else if (fs_node(n)->is_dir)
        sh_fail(sh, "edit", argv[1], FS_ERR_IS_DIR);
    else
        notepad_open_file(n);
}

void cmd_files(struct shell *sh, int argc, char **argv, char *rest)
{
    (void)rest;
    if (sh_needs_desktop(sh, "files"))
        return;
    const char *path = argc > 1 ? argv[1] : ".";
    int n = fs_resolve(sh->cwd, path);
    if (n < 0)
        sh_fail(sh, "files", path, n);
    else if (!fs_node(n)->is_dir)
        sh_fail(sh, "files", path, FS_ERR_NOT_DIR);
    else
        files_open_at(n);
}

void cmd_view(struct shell *sh, int argc, char **argv, char *rest)
{
    (void)rest;
    if (sh_needs_desktop(sh, "view"))
        return;
    if (argc < 2) {
        sh_shprintf(sh, "usage: view IMAGE\n");
        return;
    }
    int n = fs_resolve(sh->cwd, argv[1]);
    if (n < 0)
        sh_fail(sh, "view", argv[1], n);
    else if (fs_node(n)->is_dir)
        sh_fail(sh, "view", argv[1], FS_ERR_IS_DIR);
    else
        imgview_open(n);
}

void cmd_paint(struct shell *sh, int argc, char **argv, char *rest)
{
    (void)argc, (void)argv, (void)rest;
    if (!sh_needs_desktop(sh, "paint"))
        gui_open(&paint_window);
}

void cmd_mines(struct shell *sh, int argc, char **argv, char *rest)
{
    (void)argc, (void)argv, (void)rest;
    if (!sh_needs_desktop(sh, "mines"))
        gui_open(&mines_window);
}

void cmd_solitaire(struct shell *sh, int argc, char **argv, char *rest)
{
    (void)argc, (void)argv, (void)rest;
    if (!sh_needs_desktop(sh, "solitaire"))
        gui_open(&solitaire_window);
}

void cmd_tetris(struct shell *sh, int argc, char **argv, char *rest)
{
    (void)argc, (void)argv, (void)rest;
    if (!sh_needs_desktop(sh, "tetris"))
        gui_open(&tetris_window);
}

void cmd_snake(struct shell *sh, int argc, char **argv, char *rest)
{
    (void)argc, (void)argv, (void)rest;
    if (!sh_needs_desktop(sh, "snake"))
        gui_open(&snake_window);
}

void cmd_calc(struct shell *sh, int argc, char **argv, char *rest)
{
    (void)argc, (void)argv, (void)rest;
    if (!sh_needs_desktop(sh, "calc"))
        gui_open(&calc_window);
}

void cmd_taskman(struct shell *sh, int argc, char **argv, char *rest)
{
    (void)argc, (void)argv, (void)rest;
    if (!sh_needs_desktop(sh, "taskman"))
        gui_open(&taskman_window);
}

/*
 * ui starts the desktop from the text screen, and only comes back once the
 * desktop's been closed again. from inside the desktop, `ui exit` closes it.
 */
void cmd_ui(struct shell *sh, int argc, char **argv, char *rest)
{
    (void)rest;
    bool exiting = argc > 1 && strcmp(argv[1], "exit") == 0;
    if (sh->in_desktop) {
        if (exiting)
            gui_request_exit();
        else
            sh_shprintf(sh, "ui: the desktop is already running. 'ui exit' goes back to text mode.\n");
        return;
    }
    if (exiting) {
        sh_shprintf(sh, "ui: the desktop isn't running.\n");
        return;
    }
    if (!gui_start())
        sh_shprintf(sh, "ui: no BGA graphics card found, so it's text mode only.\n");
}

void cmd_exit(struct shell *sh, int argc, char **argv, char *rest)
{
    (void)argc, (void)argv, (void)rest;
    if (sh->in_desktop)
        gui_close(&terminal_window);
    else
        sh_shprintf(sh, "exit: this is the main console. 'shutdown' turns the machine off.\n");
}
