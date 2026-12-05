#pragma once
#include <abi.h>
#include <stdbool.h>
#include <stdint.h>

/*
 * the screen's modes. the kernel starts in the 80x25 text mode the bios left
 * us in, and switches the graphics card to 1280x720 when craftos asks.
 * screen_graphics gives back where the pixels are (0 if there's no card we
 * can use); screen_text puts the text mode and its font back.
 */
uint32_t screen_graphics(void);
void screen_text(void);
bool screen_is_graphics(void);
void screen_font(uint8_t *out);
