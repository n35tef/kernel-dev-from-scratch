#ifndef ELFLOADER_H
#define ELFLOADER_H

#include <stdint.h>
#include <stddef.h>

#include "elf.h"
#include "config.h"

typedef struct 
{
    char filename[MYOS_MAX_PATH];
    int in_memory_size;
    // phys mem addr that this elf file is loaded at
    void *elf_memory;
    void *virt_base_addr;
    void *virt_end_addr;
    void *phys_base_addr;
    void *phys_end_addr;
} __attribute__((packed)) elf_file;

int elf_load(const char *filename, elf_file **file_out);
void elf_close(elf_file *elf_file);

void *elf_virt_base(elf_file *file);
void *elf_virt_end(elf_file *file);
void *elf_phys_base(elf_file *file);
void *elf_phys_end(elf_file *file);

#endif