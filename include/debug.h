#ifndef __BSOD_DEBUG_H
#define __BSOD_DEBUG_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>

uint8_t get_madctl();
void lcd_set_madctl(unsigned short data);

void lcd_init();
void lcd_bsod(const char *fmt, ...) __attribute__((noreturn));

void dbg_show_noblock(unsigned short text_color, unsigned short background_color, const char *fmt, ...);

#ifdef __cplusplus
}
#endif

#endif
