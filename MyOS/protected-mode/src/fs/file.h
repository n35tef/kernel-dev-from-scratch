#ifndef FILE_H
#define FILE_H

#include "pparser.h"
#include <stdint.h>

typedef enum {
    SEEK_SET = 0,
    SEEK_CUR,
    SEEK_END
} fseek_mode_t;

typedef enum {
    FILE_MODE_READ = 0,
    FILE_MODE_WRITE,
    FILE_MODE_APPEND,
    FILE_MODE_INVALID
} file_mode_t;

typedef enum {
    FILE_STAT_READ_ONLY = 0x01,
} file_stat_flags_t;

struct file_stat
{
    file_stat_flags_t flags;
    uint32_t filesize;
};

struct disk;
typedef void*(*fs_open_function_p)(struct disk *disk, struct path_part *path, \
            file_mode_t mode);
typedef int (*fs_resolve_function_p)(struct disk *disk);
typedef int (*fs_read_function_p)(struct disk *disk, void *private, uint32_t size, \
        uint32_t nmemb, char *out);
typedef int (*fs_seek_function_p)(void *private, uint32_t offset, fseek_mode_t seek_mode);
typedef int (*fs_stat_function_p)(struct disk *disk, void *private, struct file_stat *stat);
typedef int (*fs_close_function_p)(void *private);

struct filesystem
{
    // filesystem should return zero from resolve if the provided disk is using its
    // filesystem
    fs_resolve_function_p resolve;
    fs_open_function_p open;
    fs_read_function_p read;
    fs_seek_function_p seek;
    fs_stat_function_p stat;
    fs_close_function_p close;

    char name[20];
};

struct file_descriptor
{
    // the descriptor index
    int index;
    struct filesystem * filesystem;

    // private data for internal file descriptor
    void *private;

    // the disk that the file descriptor should be used on
    struct disk *disk;
};

void fs_init();
int fopen(const char *filename, const char* mode_str);
int fread(void *ptr, uint32_t size, uint32_t nmemb, int fd);
int fseek(int fd, int offset, fseek_mode_t whence);
int fstat(int fd, struct file_stat *stat);
int fclose(int fd);
void fs_insert_filesystem(struct filesystem* filesystem);
struct filesystem *fs_resolve(struct disk *disk);


#endif