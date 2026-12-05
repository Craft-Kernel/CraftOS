#include "commands.h"

/*
 * the commands for files and folders.
 */

/* ---- files ---- */

void cmd_ls(struct shell *sh, int argc, char **argv, char *rest)
{
    (void)rest;
    const char *path = argc > 1 ? argv[1] : ".";
    int dir = fs_resolve(sh->cwd, path);
    if (dir < 0) {
        sh_fail(sh, "ls", path, dir);
        return;
    }
    if (!fs_node(dir)->is_dir) {
        sh_shprintf(sh, "%s\n", fs_node(dir)->name);
        return;
    }

    int children[FS_MAX_NODES];
    int count = fs_list(dir, children, FS_MAX_NODES);
    for (int i = 0; i < count; i++) {
        struct fs_node *n = fs_node(children[i]);
        const char *flags = n->generate ? "live" : n->readonly ? "read-only" : "";
        if (n->is_dir) {
            char name[FS_NAME_MAX + 1];
            ksnprintf(name, sizeof(name), "%s/", n->name);
            sh_shprintf(sh, "  %-24s %8s  %s\n", name, "", flags);
        } else {
            sh_shprintf(sh, "  %-24s %6u B  %s\n", n->name, fs_size(children[i]), flags);
        }
    }
    if (!count)
        sh_shprintf(sh, "  (empty)\n");
}

void cmd_cd(struct shell *sh, int argc, char **argv, char *rest)
{
    (void)rest;
    const char *path = argc > 1 ? argv[1] : "~";
    int n = fs_resolve(sh->cwd, path);
    if (n < 0)
        sh_fail(sh, "cd", path, n);
    else if (!fs_node(n)->is_dir)
        sh_fail(sh, "cd", path, FS_ERR_NOT_DIR);
    else
        sh_set_cwd(sh, n);
}

void cmd_pwd(struct shell *sh, int argc, char **argv, char *rest)
{
    (void)argc, (void)argv, (void)rest;
    char path[128];
    fs_path(sh->cwd, path, sizeof(path));
    sh_shprintf(sh, "%s\n", path);
}

void cmd_cat(struct shell *sh, int argc, char **argv, char *rest)
{
    (void)rest;
    static char buf[FS_FILE_MAX];
    if (argc < 2) {
        sh_shprintf(sh, "usage: cat FILE\n");
        return;
    }
    for (int i = 1; i < argc; i++) {
        int n = fs_resolve(sh->cwd, argv[i]);
        int len = n < 0 ? n : fs_read(n, buf, sizeof(buf));
        if (len < 0) {
            sh_fail(sh, "cat", argv[i], len);
            continue;
        }
        sh->write(buf, len);
        if (len && buf[len - 1] != '\n')
            sh->write("\n", 1);
    }
}

/*
 * echo text, echo text > file (to overwrite it) and echo text >> file (to add
 * to the end).
 */
void cmd_echo(struct shell *sh, int argc, char **argv, char *rest)
{
    (void)argc, (void)argv;
    char *redirect = strchr(rest, '>');
    if (!redirect) {
        sh_shprintf(sh, "%s\n", rest);
        return;
    }

    bool append = redirect[1] == '>';
    *redirect = '\0';
    char *text = sh_trim(rest);
    char *target = sh_trim(redirect + (append ? 2 : 1));

    int n = fs_resolve(sh->cwd, target);
    if (n < 0)
        n = fs_create(sh->cwd, target, false);
    if (n < 0) {
        sh_fail(sh, "echo", target, n);
        return;
    }
    int err = fs_write(n, text, strlen(text), append);
    if (err == 0)
        err = fs_write(n, "\n", 1, true);
    if (err < 0)
        sh_fail(sh, "echo", target, err);
}

/*
 * mkdir and touch only differ in what they make, and touch doesn't mind if
 * the file's already there.
 */
static void make(struct shell *sh, int argc, char **argv, bool is_dir)
{
    if (argc < 2) {
        sh_shprintf(sh, "usage: %s NAME\n", argv[0]);
        return;
    }
    for (int i = 1; i < argc; i++) {
        if (!is_dir && fs_resolve(sh->cwd, argv[i]) >= 0)
            continue;
        int n = fs_create(sh->cwd, argv[i], is_dir);
        if (n < 0)
            sh_fail(sh, argv[0], argv[i], n);
    }
}

void cmd_mkdir(struct shell *sh, int argc, char **argv, char *rest)
{
    (void)rest;
    make(sh, argc, argv, true);
}

void cmd_touch(struct shell *sh, int argc, char **argv, char *rest)
{
    (void)rest;
    make(sh, argc, argv, false);
}

void cmd_rm(struct shell *sh, int argc, char **argv, char *rest)
{
    (void)rest;
    if (argc < 2) {
        sh_shprintf(sh, "usage: rm PATH\n");
        return;
    }
    for (int i = 1; i < argc; i++) {
        int n = fs_resolve(sh->cwd, argv[i]);
        int err = n < 0 ? n : fs_remove(n);
        if (err < 0)
            sh_fail(sh, "rm", argv[i], err);
    }
}

void cmd_mv(struct shell *sh, int argc, char **argv, char *rest)
{
    (void)rest;
    if (argc != 3) {
        sh_shprintf(sh, "usage: mv FROM TO\n");
        return;
    }
    int n = fs_resolve(sh->cwd, argv[1]);
    int err = n < 0 ? n : fs_move(n, sh->cwd, argv[2]);
    if (err < 0)
        sh_fail(sh, "mv", argv[1], err);
}
