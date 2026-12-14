/* Copyright (C) 2023 Nikita Burnashev

Permission to use, copy, modify, and/or distribute this software
for any purpose with or without fee is hereby granted.

THIS SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND! */

#include <stdlib.h>
#include <stdio.h>
#include <stdarg.h>
#include <string.h>

#include <file.h>
#include <stockfw.h>
#include <lcd_font.h>

extern unsigned long PINMUXL;
extern unsigned long PINMUXT;
extern unsigned long GPIOLCTRL;
extern unsigned long GPIOTCTRL;

#define COLS 	(320/FONT_WIDTH_STRIDE)
#define ROWS	(240/FONT_HEIGHT)

static char *lcd_buf = NULL;
static unsigned lcd_y, lcd_x;

uint8_t get_madctl(void) {
	static uint8_t madctl = FROGGY_MADCTL;
	static bool first_call = true;

	if (first_call) {
		first_call = false;
		FILE *fp = fopen("/mnt/sda1/cfw/Deimos/madctl.bin", "rb");
		if (fp) {
			fw_fread(&madctl, 1, 1, fp);
			fclose(fp);
		}
	}

	return madctl;
}

void lcd_init(void) {
	if (!lcd_buf) lcd_buf = (char*)malloc(COLS * ROWS * sizeof(char));
	if (lcd_buf) memset(lcd_buf, ' ', COLS * ROWS * sizeof(char));
	lcd_y = lcd_x = 1;
}

static int lcd_vprintf(const char* fmt, va_list ap) {
	int ret;
	char buf[512];

	ret = vsnprintf(buf, sizeof buf, fmt, ap);

	for (char *pc = buf; *pc; pc++) {
		if (lcd_x >= COLS || *pc == '\n') {
			lcd_x = 1;
			lcd_y += 2;
			if (*pc == '\n') continue;
		}

		if (lcd_y >= ROWS) continue;

		if (*pc == '\r') {
    		lcd_x = 1;
		} else if (*pc >= ' ') {
			lcd_buf[lcd_y*COLS + lcd_x] = *pc;
			lcd_x++;
		}
	}
	return ret;
}

static void lcd_printf(const char *fmt, ...) {
	va_list ap;
	va_start(ap, fmt);
	lcd_vprintf(fmt, ap);
	va_end(ap);
}

static void lcd_pinmux_gpio(void) {
	*((volatile unsigned *)&PINMUXL + 0) &= 0xffff; // L02-03 (D0-1)
	*((volatile unsigned *)&PINMUXL + 1) = 0; // L04-07 (D2-4, WR)
	*((volatile unsigned *)&PINMUXL + 2) &= 0xff00ffff; // L10 (CS)

	*((volatile unsigned *)&PINMUXT + 0) &= 0xff; // T01-03 (RS, D11-12)
	*((volatile unsigned *)&PINMUXT + 1) &= 0xff000000; // T04-06 (D13-15)
	*((volatile unsigned *)&PINMUXT + 2) &= 0xff; // T09-11 (D5-D7)
	*((volatile unsigned *)&PINMUXT + 3) &= 0xff000000; // T12-14 (D8-10)
}

static void lcd_send(unsigned short data) {
	*((volatile unsigned *)&GPIOLCTRL + 4) = // clear L10 (CS), L07 (WR); L02-06 <- D0-4
		*((volatile unsigned *)&GPIOLCTRL + 4) & 0xfffffb03 | data << 2 & 0x7c;
	*((volatile unsigned *)&GPIOTCTRL + 4) = // T09-14 <- D5-10, D11-15 -> T02-06, tDST
		*((volatile unsigned *)&GPIOTCTRL + 4) & 0xffff8183 | data << 4 & 0x7e00 | data >> 9 & 0x7c;
	*((volatile unsigned *)&GPIOLCTRL + 4) |= 1 << 7; // set L07 (WR), tCSH
	*((volatile unsigned *)&GPIOLCTRL + 4) |= 1 << 10; // set L10 (CS)
}

static void lcd_send_cmd(unsigned char cmd) {
	*((volatile unsigned *)&GPIOTCTRL + 4) &= ~(1 << 1); // clear T01 (RS)
	lcd_send(cmd);
}

static void lcd_send_data(unsigned short data) {
	*((volatile unsigned *)&GPIOTCTRL + 4) |= 1 << 1; // set T01 (RS)
	lcd_send(data);
}

void lcd_set_madctl(unsigned short data) {
	lcd_pinmux_gpio();

	// applicable ONLY to SF2000's screen FIXME
	lcd_send_cmd(0x36); // MADCTL
	lcd_send_data(data); // MX (X mirror) MV (rotation)
}

static void lcd_set_span(unsigned char cmd, unsigned short max_val) {
	lcd_send_cmd(cmd);
	lcd_send_data(0);
	lcd_send_data(0);
	lcd_send_data(max_val >> 8);
	lcd_send_data(max_val & 255);
}

static void lcd_flush(unsigned short text_color, unsigned short background_color) {
	lcd_set_madctl(get_madctl());

	lcd_set_span(0x2a, 320 - 1); // CASET
	lcd_set_span(0x2b, 240 - 1); // RASET

	lcd_send_cmd(0x2c); // RAMWR
	for (unsigned y = 0; y < 240; y++) {
		for (unsigned x = 0; x < 320; x++) {
			unsigned row = y / FONT_HEIGHT;
			unsigned col = x / FONT_WIDTH_STRIDE;

			unsigned char symbol_index = ' '; // default to blank

			if (row < ROWS && col < COLS)
				symbol_index = lcd_buf[row * COLS + col];

			//unsigned symbol_index = lcd_buf[(y / FONT_HEIGHT) * COLS + (x / FONT_WIDTH_STRIDE)];
			unsigned i = (x % FONT_WIDTH_STRIDE), j = y % FONT_HEIGHT;
			unsigned char rem = 1 << ((i + j * FONT_WIDTH) & 7);
			unsigned offset = (i + j * FONT_WIDTH) >> 3;

			if (i < FONT_WIDTH && (lcd_font[FONT_OFFSET(symbol_index) + offset] & rem) > 0)
				lcd_send_data(text_color);
			else
				lcd_send_data(background_color);
		}
	}
}

void dbg_show_noblock(unsigned short text_color, unsigned short background_color, const char *fmt, ...) {
	os_disable_interrupt();
	lcd_init();
	va_list ap;
	va_start(ap, fmt);
	lcd_vprintf(fmt, ap);
	va_end(ap);
	
	lcd_x = 41;
	lcd_printf("]\r         [");

	for (int i=0; i<30; i++) {
		lcd_printf(".");
		lcd_flush(text_color, background_color);
	}

	os_enable_interrupt();
}

void lcd_bsod(const char *fmt, ...) {
	os_disable_interrupt();
	lcd_init();

	va_list ap;
	va_start(ap, fmt);
	lcd_vprintf(fmt, ap);
	va_end(ap);

	lcd_flush(0xffff, 0x1f); // White text, Blue background 
	do {
	} while (1);
}
