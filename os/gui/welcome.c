#include "desktop.h"

/*
 * the welcome and system windows.
 */

/* ---- the two small windows that live here ---- */

static void draw_welcome(struct window *win, int cx, int cy, int cw, int ch)
{
    (void)win, (void)cw, (void)ch;
    ui_logo(cx + 6, cy + 6, 48);
    ui_text_bold(cx + 62, cy + 14, "Welcome to CraftOS!", C_BLACK);
    ui_text(cx + 62, cy + 32, "A tiny desktop on the Craft Kernel.", C_BLACK);

    static const char *const tips[] = {
        "- Drag edges to resize, F11 for full screen.",
        "- Double-click an icon to open it.",
        "- Explore / in Craft Explorer or the Terminal.",
        "- Drag files into folders or the Recycle Bin.",
        "- Ctrl+Alt+Del opens the Task Manager.",
    };
    for (int i = 0; i < 5; i++)
        ui_text(cx + 12, cy + 70 + i * 20, tips[i], C_BLACK);
}

static void draw_system(struct window *win, int cx, int cy, int cw, int ch)
{
    (void)win, (void)cw, (void)ch;
    char line[64];

    ui_status_icon(ICON_INFO, cw - 32 - 10 + cx, cy + 8, 32);
    ui_text_bold(cx + 10, cy + 8, OS_NAME " " OS_VERSION, C_BLACK);
    ui_text(cx + 10, cy + 28, "Kernel:  " KERNEL_NAME, C_BLACK);

    ksnprintf(line, sizeof(line), "Memory:  %u MiB", system_mem_kib() / 1024);
    ui_text(cx + 10, cy + 46, line, C_BLACK);

    ui_text(cx + 10, cy + 64, "Display: 1280 x 720, 32-bit", C_BLACK);

    uint32_t up = timer_ticks() / timer_hz();
    ksnprintf(line, sizeof(line), "Uptime:  %u:%02u:%02u", up / 3600, up / 60 % 60, up % 60);
    ui_text(cx + 10, cy + 82, line, C_BLACK);
}

struct window gui_welcome_window = {
    .title = "Welcome", .proc = "welcome", .icon = "craft", .x = 200, .y = 60, .w = 400, .h = 210,
    .draw = draw_welcome,
};

struct window gui_system_window = {
    .title = "System", .proc = "system", .icon = "settings", .x = 260, .y = 190, .w = 300, .h = 150,
    .draw = draw_system,
};
