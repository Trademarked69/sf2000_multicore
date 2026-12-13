/* Copyright (C) 2023 Nikita Burnashev

Permission to use, copy, modify, and/or distribute this software
for any purpose with or without fee is hereby granted.

THIS SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND! */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <file.h>
#include <libretro.h>
#include <frontend_api.h>
#include <stockfw.h>
#include <debug.h>

static void init_once();
static void full_cache_flush();

#define MAXPATH 255
static char *corefile = NULL;
static char *romfile = NULL;
static char *tmpbuffer = NULL;

// the expected template for file_path is - [corename];[directory];[rom filename].gba
bool parse_filename(const char *file_path, const char **corename, const char **directory, const char **filename) {
    char *s = strncpy(tmpbuffer, file_path, MAXPATH);
    *corename = s;

    char *p = strchr(s, ';');
    if (!p) return false;
    *(p++) = 0;

    char *d = strchr(p, ';');
    if (d) {
		*directory = p;
		*(d++) = 0;
	} else { // Workaround for supporting [corename];[rom filename].gba
		*directory = s;
		d = p;
	}

    *filename = d;
    char *ext = strrchr(d, '.');
    if (!ext) return false;
    *(ext) = 0;

    return true;
}

// Uses romfile to save space
static bool try_gba_stub(const char *file_path, const char **corename, const char **directory, const char **filename) {
	// ptr_gs_run_game_file contains the file without /mnt/sda1, less filename cleanup
	if (parse_filename(ptr_gs_run_game_file, corename, directory, filename)) return true;
		
	FILE *fp = fopen(file_path, "r");
	if(!fp) return false;

	size_t bytesRead = fw_fread(romfile, 1, MAXPATH - 2, fp);
	fclose(fp);

	romfile[bytesRead] = '.';
	romfile[bytesRead + 1] = '\0';
	return parse_filename(romfile, corename, directory, filename);
}

void load_and_run_core(const char *file_path, int load_state) {
	init_once();

	const char *corename;
	const char *directory;
	const char *filename;

    unsigned short txt_color = 0xffff;  // white
    unsigned short bg_color = 0x0000;   // black

    FILE *fp = fopen("/mnt/sda1/bios/colors.bin", "rb");
    if (fp) {
    	fw_fread(&txt_color, sizeof(unsigned short), 1, fp);
   		fw_fread(&bg_color, sizeof(unsigned short), 1, fp);
    	fclose(fp);
	}

	if(!try_gba_stub(file_path, &corename, &directory, &filename)) {
		run_gba(file_path, load_state);
		return;
	}

	full_cache_flush(); // Just incase this is loaded from within a core
	strncpy(ptr_gs_run_game_file, filename, MAXPATH); // Clean up the filename, used by frontend save states

	void *frontend_load_addr = (void*)0x87800000;
	FILE *pf;
	size_t frontend_size;

	/* wait for the sound thread to exit, replicated in all run_... functions */
	g_snd_task_flags = g_snd_task_flags & 0xfffe;
	while (g_snd_task_flags != 0) {
		dly_tsk(1);
	}

	/* FIXME! all of it!! */
	RAMSIZE = 0x87000000;

	snprintf(corefile, MAXPATH, "%s/Phobos/cores/%s.mars", CFW_FOLDER_DIRECTORY, corename);
	snprintf(romfile, MAXPATH, "%s/%s/%s", ROMS_DIRECTORY, directory, filename);
	bool argent = (fs_access(corefile, 0) == 0) && (pf = fopen(FRONTEND_FILE, "rb"));

	// this will show a loading screen when loading a rom.
	// it will act as an indicator that a custom core and not a stock emulator is running.
	dbg_show_noblock(txt_color, bg_color,"\n %s\n\n %s\n\n %s/%s \n\n ", argent ? "Deimos: MARS" : "Deimos: SF2K", corename, directory, filename);

	if (!argent) {
		snprintf(corefile, MAXPATH, "%s/Deimos/cores/%s.sf2k", CFW_FOLDER_DIRECTORY, corename);
		frontend_load_addr = (void*)0x87000000;
		pf = fopen(corefile, "rb");
		if (!pf) return;
	}
	
	fseeko(pf, 0, SEEK_END);
	frontend_size = ftell(pf);
	fseeko(pf, 0, SEEK_SET);
	fw_fread(frontend_load_addr, 1, frontend_size, pf);
	fclose(pf);

	full_cache_flush();

	struct retro_frontend_t *frontend_api = NULL;

	if (argent) {
		// More or less the same as below, just the frontend.sf2k holds the argent loader and loads the core itself
		frontend_entry_t frontend_entry = frontend_load_addr;
		frontend_api = frontend_entry(corefile);
	} else {
		// address of the core entry function resides at the begining of the loaded core
		// the entry function clears core's .bss and return the core's exported api
		old_core_entry_t frontend_entry = frontend_load_addr;
		frontend_api = frontend_entry();
	}

	frontend_api->retro_set_video_refresh(retro_video_refresh_cb);
	frontend_api->retro_set_audio_sample_batch(retro_audio_sample_batch_cb);
	frontend_api->retro_set_input_poll(retro_input_poll_cb);
	frontend_api->retro_set_input_state(retro_input_state_cb);
	frontend_api->retro_set_environment(retro_environment_cb);

	frontend_api->retro_init();

	g_retro_game_info.path = romfile;
	g_retro_game_info.data = gp_buf_64m;
	g_retro_game_info.size = g_run_file_size;

	gfn_retro_get_region	= frontend_api->retro_get_region;
	gfn_get_system_av_info	= frontend_api->retro_get_system_av_info;
	gfn_retro_load_game		= frontend_api->retro_load_game;
	gfn_retro_unload_game	= frontend_api->retro_unload_game;
	gfn_retro_run			= frontend_api->retro_run;

	run_emulator(load_state);
	frontend_api->retro_deinit();
}

/* FIXME gets repetitive but we really need this $ra (in lib.c, too) */

void hook_sys_watchdog_reboot(void)
{
	unsigned ra;
	asm volatile ("move %0, $ra" : "=r" (ra));
	lcd_bsod("assert at 0x%08x", ra);
}

void hook_exception_handler(unsigned code)
{
	unsigned ra;
	asm volatile ("move %0, $ra" : "=r" (ra));
	lcd_bsod("exception %d at 0x%08x", code, ra);
}

static void clear_bss()
{
	extern void *__bss_start;
	extern void *_end;

    void *start = &__bss_start;
    void *end = &_end;

	memset(start, 0, end - start);
}

static void init_once()
{
	static bool first_call = true;
	if (!first_call)
		return;

	first_call = false;

	clear_bss();
	lcd_init();

#if defined(CLEAR_LOG_ON_BOOT)
	xlog_clear();
#endif

	corefile = malloc(MAXPATH);
	romfile = malloc(MAXPATH);
	tmpbuffer = malloc(MAXPATH);
}

static void full_cache_flush()
{
	unsigned idx;

	// Index_Writeback_Inv_D
	for (idx = 0x80000000; idx <= 0x80004000; idx += 16) // all of D-cache
		asm volatile("cache 1, 0(%0); cache 1, 0(%0)" : : "r"(idx));

	asm volatile("sync 0; nop; nop");

	// Index_Invalidate_I
	for (idx = 0x80000000; idx <= 0x80004000; idx += 16) // all of I-cache
		asm volatile("cache 0, 0(%0); cache 0, 0(%0)" : : "r"(idx));

	asm volatile("nop; nop; nop; nop; nop"); // ehb may be nop on this core
}
