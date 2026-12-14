#include <stddef.h>
#include <stdio.h>
#include <stdarg.h>
#include <string.h>

#include <deimos.h>
#include <file.h>
#include <libretro.h>
#include <logging.h>
#include <options.h>
#include <stockfw.h>

#define fw_fps_counter_enable   ((int *)__fw_fps_counter_enable)
#define fw_fps_counter          ((int *)__fw_fps_counter)
#define fw_fps_counter_format   ((char *)__fw_fps_counter_format)

// OSD vars
bool gb_temporary_osd = false;
char osd_message[MAXPATH];
uint32_t g_osd_time = 0;

// Show osd message
int show_osd_message(const char *message) {
	if (g_enable_osd) {
		gb_temporary_osd = true;
		if (!g_fps_counter) *fw_fps_counter_enable = 1; // Don't change fps if fps is enabled
		sprintf(fw_fps_counter_format, message);
		g_osd_time = os_get_tick_count();
	}
}

static bool is_file_exists(const char *path)
{
	return fs_access(path, 0) == 0;
}

static bool is_xlog_enabled()
{
	static bool enabled;
	static bool first_call = true;

	if (first_call)
	{
		first_call = false;

		// only allow logging if log file already exists
		enabled = is_file_exists(LOG_FILENAME);
	}

	return enabled;
}

void xlog_clear()
{
	if (!is_xlog_enabled())
		return;

	// we don't have a fs delete function, so instead just truncate the log file
	FILE *hlog = fopen(LOG_FILENAME, "w");
	if (!hlog)
		return;

	fclose(hlog);
	fs_sync(LOG_FILENAME);
}

void xlog(const char *fmt, ...)
{
	if (!is_xlog_enabled())
		return;

	// TODO: currently simply open and close the log file after each print.
	// yes it might be slow, but it also allows both the loader and the dynamically
	// loaded cores to have and use their own copy of xlog without conflicts.
	// 
	// should consider changing hlog to be static and only open the log file once.
	// but in that case the cores should not have their own xlog, but rather the loader
	// would pass its xlog to the cores, so that there would be only one open hlog handle.

	FILE* hlog = fopen(LOG_FILENAME, "a");
	if (!hlog)
		return;

	char buffer[999];

	va_list args;
	va_start(args, fmt);
	vsnprintf(buffer, sizeof(buffer), fmt, args);
	va_end(args);

	fwrite(buffer, strlen(buffer), 1, hlog);
	fclose(hlog);

	fs_sync(LOG_FILENAME);
}

void frontend_log_cb(enum retro_log_level level, const char *tag, const char *fmt, ...) {
    char buffer[500];

    va_list args;
    va_start(args, fmt);
    vsnprintf(buffer, sizeof(buffer), fmt, args);
    va_end(args);

    // Determine the log level string
	// TODO: Add a setting to block logs as a whole and specific log levels
	// Users will probably only want WARN and ERROR logs
    const char *level_str = "";
    switch (level) {
        case RETRO_LOG_DEBUG: level_str = "DEBUG"; break;
        case RETRO_LOG_INFO: level_str = "INFO"; break;
        case RETRO_LOG_WARN: level_str = "WARN"; break;
        case RETRO_LOG_ERROR: level_str = "ERROR"; break;
        default: break;
    }
    xlog("[%s][%s] %s", tag, level_str, buffer);
}

void core_log_cb(enum retro_log_level level, const char *fmt, ...) {
    char buffer[500];

    va_list args;
    va_start(args, fmt);
    vsnprintf(buffer, sizeof(buffer), fmt, args);
    va_end(args);

    // Determine the log level string
	// TODO: Add a setting to block logs as a whole and specific log levels
	// Users will probably only want WARN and ERROR logs
    const char *level_str = "";
    switch (level) {
        case RETRO_LOG_DEBUG: level_str = "DEBUG"; break;
        case RETRO_LOG_INFO: level_str = "INFO"; break;
        case RETRO_LOG_WARN: level_str = "WARN"; break;
        case RETRO_LOG_ERROR: level_str = "ERROR"; break;
        default: break;
    }
    xlog("[CORE][%s] %s", level_str, buffer);
}
