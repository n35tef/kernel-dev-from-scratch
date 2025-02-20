#include "pparser.h"
#include "kernel.h"
#include "myos_string.h"
#include "kheap.h"
#include "memory.h"
#include "status.h"
#include "config.h"

static int pathparser_path_valid_format(const char *filename)
{
    int len = strnlen(filename, MYOS_MAX_PATH);
    return (len >= 3 && is_digit(filename[0]) && memcmp((void *)&filename[1], ":/", 2) == 0);
}

static int pathparser_get_drive_by_path(const char **path)
{
    if (!pathparser_path_valid_format(*path))
        return -EBADPATH;
    
    int drive_no = to_int_digit(*path[0]);

    // Add 3 bytes to skip driver number 0:/
    *path += 3;
    return drive_no;
}

static struct path_root *pathparser_create_root(int drive_no)
{
    struct path_root *path_r = kzalloc(sizeof(struct path_root));
    if (!path_r)
        return 0;
    path_r->drive_no = drive_no;
    path_r->first = 0;

    return path_r;
}

static const char *pathparser_get_path_part(const char **path)
{
    char *result_path_part = kzalloc(MYOS_MAX_PATH);
    if (!result_path_part)
        return 0;
    int i = 0;
    while (**path != '/' && **path != 0) {
        result_path_part[i] = **path;
        *path += 1;
        i++;
    }
    if (**path == '/') {
        // skip slash to avoid problems
        *path += 1;
    }
    if (i == 0) {
        kfree(result_path_part);
        result_path_part = 0;
    }

    return result_path_part;
}

static struct path_part *pathparser_parse_path_part(struct path_part *last, const char **path)
{
    const char *pp_string = pathparser_get_path_part(path);
    if (!pp_string)
        return 0;
    struct path_part *part = kzalloc(sizeof(struct path_part));
    if (!part) {
        kfree((void *)pp_string);
        return 0;
    }
    part->part = pp_string;
    part->next = 0;

    if (last) {
        last->next = part;
    }

    return part;
}

void pathparser_free(struct path_root *root)
{
    struct path_part *part = root->first;
    while(part) {
        struct path_part *next_part = part->next;
        kfree((void *)part->part);
        kfree(part);
        part = next_part;
    }
    kfree(root);
}

struct path_root *pathparser_parse(const char *path, const char *current_dir_path)
{
    int res = 0;
    const char *tmp_path = path;
    struct path_part *part = 0;
    struct path_part *first_part = 0;
    struct path_root *path_root = 0;

    if (strlen(path) > MYOS_MAX_PATH)
        goto err;
    res = pathparser_get_drive_by_path(&tmp_path);
    if (res < 0)
        goto err;
    path_root = pathparser_create_root(res);
    if (!path_root)
        goto err;
    first_part = pathparser_parse_path_part(NULL, &tmp_path);
    if (!first_part)
        goto err;

    path_root->first = first_part;
    part = pathparser_parse_path_part(first_part, &tmp_path);
    while (part) {
        part = pathparser_parse_path_part(part, &tmp_path);
    }
    return path_root;
err:
    if (path_root) {
        kfree(path_root);
    }
    if (first_part) {
        kfree(first_part);
    }
    return NULL;
}
