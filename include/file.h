#ifndef __FILE_H
#define __FILE_H

#define MAXPATH 	255

#define SDCARD_DIRECTORY      "/mnt/sda1"
#define CFW_FOLDER_DIRECTORY  SDCARD_DIRECTORY "/cfw"
#define ROMS_DIRECTORY        SDCARD_DIRECTORY "/ROMS"
#define ASSETS_DIRECTORY      CFW_FOLDER_DIRECTORY "/assets"
#define SYSTEM_DIRECTORY      CFW_FOLDER_DIRECTORY "/bios"
#define CONFIG_DIRECTORY      CFW_FOLDER_DIRECTORY "/configs"
#define LOGS_DIRECTORY        CFW_FOLDER_DIRECTORY "/logs"
#define LOG_FILENAME          LOGS_DIRECTORY       "/Multicore.log"
#define SAVE_DIRECTORY        CFW_FOLDER_DIRECTORY "/saves"
#define CORES_DIRECTORY       CFW_FOLDER_DIRECTORY "/Phobos/cores"
#define FRONTEND_FILE         CFW_FOLDER_DIRECTORY "/Deimos/frontend.sf2k"
#define BORDERS_DIRECTORY     CFW_FOLDER_DIRECTORY "/Deimos/borders"
#define SAVESTATE_DIRECTORY   CFW_FOLDER_DIRECTORY "/Deimos/savestates"
#define SCREENSHOTS_DIRECTORY CFW_FOLDER_DIRECTORY "/Deimos/screenshots"

extern int create_dir(const char *path);
extern void extract_extension(const char *filename, char **extension);
extern void extract_path_components(const char *filepath, char **dir, char **filename, char **extension);

extern void save_srm(int slot);
extern void load_srm(int slot);

#endif //__FILE_H
