#pragma once
#include <abi.h>
#include <stdbool.h>

/*
 * the sb16 sound card, through the kernel. all craftos can do with it is
 * play one of its chimes (CHIME_BOOT, CHIME_DESKTOP or CHIME_DIALOG from
 * abi.h), which happens in the background, and stays quiet when there's no
 * card.
 */
bool sound_present(void);
void sound_chime(int which);
