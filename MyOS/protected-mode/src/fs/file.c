#include "file.h"
#include "config.h"
#include "memory.h"
#include "status.h"
#include "kheap.h"
#include "kernel.h"
#include "fat16.h"
#include "disk.h"
#include "myos_string.h"

struct filesystem *filesystems[MYOS_MAX_FILESYSTEMS];
struct file_descriptor *file_descriptors[MYOS_MAX_FILE_DESCRIPTORS];

static struct filesystem **fs_get_free_filesystem()
{
    int i;
    for (i = 0; i < MYOS_MAX_FILESYSTEMS; i++) {
        if (filesystems[i] == 0)
            return &filesystems[i];
    }

    return 0;
}

void fs_insert_filesystem(struct filesystem *filesystem)
{
    struct filesystem **fs;
    fs = fs_get_free_filesystem();
    if (fs == 0) {
        // panic
        kprint("Problem inserting filesystem");
        while (1) { }
    }
    *fs = filesystem;
}

static void fs_static_load()
{
    fs_insert_filesystem(fat16_init());
}

void fs_load()
{
    memset(filesystems, 0, sizeof(filesystems));
    fs_static_load();
}

void fs_init()
{
    memset(file_descriptors, 0, sizeof(file_descriptors));
    fs_load();
}

static void file_free_descriptor(struct file_descriptor *desc)
{
    file_descriptors[desc->index-1] = 0;
    kfree(desc);
}

static int file_new_descriptor(struct file_descriptor **desc_out)
{
    int res = -ENOMEM;
    for (int i = 0; i < MYOS_MAX_FILE_DESCRIPTORS; i++) {
        if (file_descriptors[i] == 0) {
            struct file_descriptor *desc = kzalloc(sizeof(struct file_descriptor));
            // descriptors start at 1
            desc->index = i+1;
            file_descriptors[i] = desc;
            *desc_out = desc;
            res = 0;
            break;
        }
    }
    return res;
}

static struct file_descriptor* file_get_descriptor(int fd)
{
    if (fd <= 0 || fd >= MYOS_MAX_FILE_DESCRIPTORS)
        return 0;

    // Descriptors start at 1
    int index = fd - 1;
    
    return file_descriptors[index];
}

struct filesystem *fs_resolve(struct disk *disk)
{
    struct filesystem *fs = 0;
    for (int i = 0; i < MYOS_MAX_FILESYSTEMS; i++) {
        if (filesystems[i] != 0 && filesystems[i]->resolve(disk) == 0) {
            fs = filesystems[i];
            break;
        }
    }

    return fs;
}

file_mode_t file_get_mode_by_string(const char *str)
{
    file_mode_t mode = FILE_MODE_INVALID;
    if (strncmp(str, "r", 1) == 0)
        mode = FILE_MODE_READ;
    else if (strncmp(str, "w", 1) == 0)
        mode = FILE_MODE_WRITE;
    else if (strncmp(str, "a", 1) == 0)
        mode = FILE_MODE_APPEND;

    return mode;
}
int fopen(const char *filename, const char *mode_str)
{
    struct disk *disk = NULL;
    file_mode_t mode = FILE_MODE_INVALID;
    void *descriptor_private_data = NULL;
    struct file_descriptor *desc = 0;
    struct path_root *root_path = pathparser_parse(filename, NULL);
    if (!root_path || !root_path->first)
        goto err;

    disk = disk_get(root_path->drive_no);
    if (!disk)
        goto err;

    if (!disk->filesystem)
        goto err;

    mode = file_get_mode_by_string(mode_str);
    if (mode == FILE_MODE_INVALID)
        goto err;

    descriptor_private_data = disk->filesystem->open(disk, root_path->first, mode);
    if (!descriptor_private_data)
        goto err;
    
    if (file_new_descriptor(&desc) < 0)
        goto err;

    desc->filesystem = disk->filesystem;
    desc->private = descriptor_private_data;
    desc->disk = disk;

    return desc->index;
err:
    if (root_path) {
        pathparser_free(root_path);
        root_path = NULL;
    }
    if (disk && descriptor_private_data) {
        disk->filesystem->close(descriptor_private_data);
        descriptor_private_data = NULL;
    }
    if (desc) {
        file_free_descriptor(desc);
        desc = NULL;
    }
    return 0;
}

int fread(void *ptr, uint32_t size, uint32_t nmemb, int fd)
{
    int res = 0;
    if (size == 0 || nmemb == 0 || fd < 1)
        return -EINVARG;

    struct file_descriptor *desc = file_get_descriptor(fd);
    if (!desc)
        return -EINVARG;

    res = desc->filesystem->read(desc->disk, desc->private, size, nmemb, (char *) ptr);

    return res;
}

int fseek(int fd, int offset, fseek_mode_t whence)
{
    int res = 0;
    struct file_descriptor *desc = file_get_descriptor(fd);
    if (!desc)
        return -EIO;
    res = desc->filesystem->seek(desc->private, offset, whence);

    return res;
}

int fstat(int fd, struct file_stat *stat)
{
    int res = 0;
    struct file_descriptor *desc = file_get_descriptor(fd);
    if (!desc)
        return -EIO;
    res = desc->filesystem->stat(desc->disk, desc->private, stat);
    return res;
}

int fclose(int fd)
{
    int res = 0;
    struct file_descriptor *desc = file_get_descriptor(fd);
    if (!desc)
        return -EIO;
    res = desc->filesystem->close(desc->private);
    if (res == MYOS_ALL_OK)
        file_free_descriptor(desc);
    return res;
}