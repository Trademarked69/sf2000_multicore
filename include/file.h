#ifndef __FILE_H
#define __FILE_H

#define MAXPATH 	255

#define SDCARD_DIRECTORY    "/mnt/sda1"
#define SYSTEM_DIRECTORY SDCARD_DIRECTORY "/HCRTOS/bios"
#define ASSETS_DIRECTORY SDCARD_DIRECTORY "/HCRTOS/assets"
#define SAVE_DIRECTORY   SDCARD_DIRECTORY "/saves"
#define CONFIG_DIRECTORY SDCARD_DIRECTORY "/configs"
#define ROMS_DIRECTORY   SDCARD_DIRECTORY "/ROMS"

extern int create_dir(const char *path);
extern void extract_extension(const char *filename, char **extension);
extern void extract_path_components(const char *filepath, char **dir, char **filename, char **extension);

extern void save_srm(int slot);
extern void load_srm(int slot);

#endif //__FILE_H