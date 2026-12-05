#pragma once

#include <apps.h>
#include <fs.h>
#include <gfx.h>
#include <image.h>
#include <string.h>

/*
 * paint: a 320x224 canvas, four tools (pencil, brush, eraser and fill), a
 * palette of 16 colours, and ways to get pictures in and out. open loads a
 * .cimg onto the canvas, and export saves the canvas as one, which the file
 * manager and the image viewer can then open like any other picture.
 *
 * while the mouse button is held, every move draws a line from the last point
 * to the new one, so quick strokes don't break up into dots.
 */

#define CANVAS_W  320
#define CANVAS_H  224
#define BUTTON_H  22
#define CANVAS_Y  32
#define SWATCH    18

enum { TOOL_PENCIL, TOOL_BRUSH, TOOL_ERASER, TOOL_FILL };

enum { BTN_PENCIL, BTN_BRUSH, BTN_ERASER, BTN_FILL, BTN_CLEAR, BTN_OPEN, BTN_EXPORT, BTN_COUNT };

/* paint.c */
extern uint32_t paint_pixels[CANVAS_W * CANVAS_H];
extern int paint_tool;
extern uint32_t paint_color;
void paint_clear_canvas(void);
void paint_stamp(int x, int y);
void paint_line(int x0, int y0, int x1, int y1);
void paint_fill(int x, int y);

/* file.c */
void paint_export_named(const char *name, void *ctx);
void paint_open_named(const char *name, void *ctx);

/* window.c */
void paint_draw(struct window *win, int cx, int cy, int cw, int ch);
bool paint_click(struct window *win, int x, int y, bool double_click);
bool paint_drag(struct window *win, int x, int y);
