#ifndef DISK_H
#define DISK_H

#include "file.h"

typedef unsigned int disk_type_t;

// represents a real physical hard disk
#define MYOS_DISK_TYPE_REAL 0

struct disk {
    int                 id;
    disk_type_t         type;
    int                 sector_size;
    struct filesystem * filesystem;
    void                *fs_private;
};

void disk_search_and_init();
struct disk *disk_get(int index);
int disk_read_block(struct disk *disk, unsigned int lba, int total, void *buf);

#endif