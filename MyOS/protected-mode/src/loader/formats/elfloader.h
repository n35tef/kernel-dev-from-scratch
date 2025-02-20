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


elf_file *elf_file_new();
void elf_file_free(elf_file* file);

void *elf_virt_base(elf_file *file);
void *elf_virt_end(elf_file *file);
void *elf_phys_base(elf_file *file);
void *elf_phys_end(elf_file *file);

elf32_phdr *elf_pheader(elf_header *header);

elf_header *elf_header_get(elf_file *file);
elf32_shdr *elf_sheader_get(elf_header *header);
void *elf_memory_get(elf_file *file);
elf32_phdr *elf_program_header_get(elf_header *header, int index);
elf32_shdr *elf_section_get(elf_header *header, int index);
void *elf_phdr_phys_address(elf_file *file, elf32_phdr *phdr);

#endif