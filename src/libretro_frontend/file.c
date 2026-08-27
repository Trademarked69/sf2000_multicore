#include <stdio.h>
#include <stdint.h>
#include <stdbool.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include <deimos.h>
#include <file.h>
#include <libretro.h>
#include <logging.h>
#include <options.h>

// Make a directory if it doesn't exist
int create_dir(const char *path) {
	if (fs_access(path, 0) != 0) {
        frontend_log_cb(RETRO_LOG_INFO, "FRONTEND" ,"filepath: creating %s\n", path);
        fs_mkdir(path, 0755);
		fs_sync(path);
    }
}

void extract_extension(const char *filename, char **extension) {
    char *dot = strrchr(filename, '.');
	if (dot == NULL) {
        *extension = NULL;
    } else {
        *extension = strdup(dot + 1);
    }
}

void extract_path_components(const char *filepath, char **dir, char **filename, char **extension) {
    // Copy filepath to avoid modifying the original string
    char *path_copy = strdup(filepath);

    // Extract directory part by finding the last slash
    char *last_slash = strrchr(path_copy, '/');
    *last_slash = '\0';
    *dir = strdup(path_copy);
    *filename = strdup(last_slash + 1);
    extract_extension(*filename, extension);

	if (*extension != NULL) {
        char *dot = strrchr(*filename, '.');
        if (dot != NULL) {
            *dot = '\0';
        }
    }

    free(path_copy);
}

/*		SRM Files		*/
static void build_srm_filepath(char *filepath, size_t size, const char *basename, const char *extension, int slot, const char * type) {
    char ext[5];
    if (slot) snprintf(ext, 5, "%s%d", extension, slot);
    else snprintf(ext, 5, "%s", extension);
    
	char directory[MAXPATH] = SAVE_DIRECTORY;
	create_dir(directory); // Make sure SAVE_DIRECTORY exists 

	if(g_per_core_srm){
		snprintf(directory, size, "%s/%s", SAVE_DIRECTORY, sysinfo.library_name);
		create_dir(directory);	// Make sure SAVE_DIRECTORY/sysinfo.library_name exists 
	}

	snprintf(filepath, size, "%s/%s.%s", directory, basename, extension);
    frontend_log_cb(RETRO_LOG_INFO, "FRONTEND" ,"%s_%s file: %s\n", type, extension, filepath);
}

void save_srm(int slot) {
    char ram_filepath[MAXPATH];

    char basename[MAXPATH];
	fill_pathname_base(basename, saved_game_info.path, sizeof(basename));
	path_remove_extension(basename);

    // Save SRM
    build_srm_filepath(ram_filepath, sizeof(ram_filepath), basename, "srm", slot, "Save");
    size_t save_size = retro_get_memory_size(RETRO_MEMORY_SAVE_RAM);	
	if(save_size == 0) return;
	FILE *ram_file = fopen(ram_filepath, "wb");
	if (!ram_file) return;
	fwrite(retro_get_memory_data(RETRO_MEMORY_SAVE_RAM), save_size, 1, ram_file);
    fclose(ram_file);
    fs_sync(ram_filepath);

	// Save RTC
    build_srm_filepath(ram_filepath, sizeof(ram_filepath), basename, "rtc", slot, "Save");
    size_t rtc_size = retro_get_memory_size(RETRO_MEMORY_RTC);
    if (rtc_size == 0) return;
    FILE *rtc_file = fopen(ram_filepath, "wb");
    if (!rtc_file) return;
    fwrite(retro_get_memory_data(RETRO_MEMORY_RTC), rtc_size, 1, rtc_file);
    fclose(rtc_file);
    fs_sync(ram_filepath);
}

void load_srm(int slot) {
    char ram_filepath[MAXPATH];

    char basename[MAXPATH];
	fill_pathname_base(basename, saved_game_info.path, sizeof(basename));
	path_remove_extension(basename);

    // Load SRM
    build_srm_filepath(ram_filepath, sizeof(ram_filepath), basename, "srm", slot, "Load");
	size_t save_size = retro_get_memory_size(RETRO_MEMORY_SAVE_RAM);
    FILE *ram_file = fopen(ram_filepath, "rb");
	if (!ram_file) return;
	fseeko(ram_file, 0, SEEK_END);
	size_t ram_file_size = ftell(ram_file);
	fseeko(ram_file, 0, SEEK_SET);

	if(ram_file_size < save_size){
		save_size = ram_file_size;
	}

	if(save_size == 0){
		fclose(ram_file);
		return;
	}

	fread(retro_get_memory_data(RETRO_MEMORY_SAVE_RAM), 1, save_size, ram_file);
	fclose(ram_file);

	// Load RTC
    build_srm_filepath(ram_filepath, sizeof(ram_filepath), basename, "rtc", slot, "Load");
    size_t rtc_size = retro_get_memory_size(RETRO_MEMORY_RTC);
    FILE *rtc_file = fopen(ram_filepath, "rb");
    if (!rtc_file) return;
    fseeko(rtc_file, 0, SEEK_END);
    size_t rtc_file_size = ftell(rtc_file);
    fseeko(rtc_file, 0, SEEK_SET);

    if (rtc_file_size < rtc_size) {
        rtc_size = rtc_file_size;
    }

    if (rtc_size == 0) {
        fclose(rtc_file);
        return;
    }

    fread(retro_get_memory_data(RETRO_MEMORY_RTC), 1, rtc_size, rtc_file);
    fclose(rtc_file);
}