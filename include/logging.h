#ifndef __LOGGING_H
#define __LOGGING_H

#include <stdbool.h>
#include <stdint.h>

#include <libretro.h>

#include <file.h>
#include <stockfw.h>

extern bool gb_temporary_osd;
extern char osd_message[MAXPATH];
extern uint32_t g_osd_time;

int show_osd_message(const char *message);
void frontend_log_cb(enum retro_log_level level, const char *tag, const char *fmt, ...);
void core_log_cb(enum retro_log_level level, const char *fmt, ...);

void xlog_clear();
void xlog(const char *fmt, ...);
#define XLOG(format, ...) xlog("%s:%d:%s " format, __FILE__, __LINE__, __func__, ##__VA_ARGS__)

#endif //__LOGGING_H
