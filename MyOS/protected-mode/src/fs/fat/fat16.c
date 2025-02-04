#include "fat16.h"
#include "string.h"
#include "status.h"

int fat16_resolve(struct disk *disk);
void *fat16_open(struct disk *disk, struct path_part *path, file_mode_t mode);

struct filesystem fat16_fs = 
{
    .open = fat16_open,
    .resolve = fat16_resolve
};

struct filesystem *fat16_init()
{
    strcpy(fat16_fs.name, "FAT16");
    return &fat16_fs;
}

int fat16_resolve(struct disk *disk)
{
    return 0;
}

void *fat16_open(struct disk *disk, struct path_part *path, file_mode_t mode)
{
    return 0;
}