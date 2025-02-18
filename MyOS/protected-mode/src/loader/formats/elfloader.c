#include <stdbool.h>
#include "file.h"
#include "elfloader.h"
#include "status.h"
#include "memory.h"
#include "kheap.h"
#include "string.h"
#include "paging.h"
#include "kernel.h"
#include "config.h"

const char *elf_signature[] = {0x7f, 'E', 'L', 'F'};

static bool elf_valid_signature(void *buffer)
{
    return memcmp(buffer, (void*) elf_signature, sizeof(elf_signature)) == 0;
}

static bool elf_valid_class(elf_header *header)
{
    // class none removed 
    return header->e_ident[EI_CLASS] == ELFCLASS32;
}

static bool elf_valid_encoding(elf_header *header)
{
    bool lsb = header->e_ident[EI_DATA] == ELFDATA2LSB;
    bool none = header->e_ident[EI_DATA] == ELFDATANONE;

    return (none || lsb);
}

static bool elf_is_executable(elf_header *header)
{
    return (header->e_type == ET_EXEC) && (header->e_entry >= MYOS_PGM_VIRT_ADDR);
}

static bool elf_has_program_header(elf_header *header)
{
    return header->e_phoff != 0;
}

void *elf_memory(elf_file *file)
{
    return file->elf_memory;
}

elf_header *elf_header(elf_file *file)
{
    return file->elf_memory;
}

elf32_shdr *elf_sheader(elf_header *header)
{
    return (elf32_shdr*)((int)header + header->e_shoff);
}

elf32_phdr *elf_pheader(elf_header *header)
{
    if (!header->e_phoff)
        return 0;
    return (elf32_phdr *)((int)header + header->e_phoff);
}

elf32_phdr *elf_program_header(elf_header *header, int index)
{
    return &elf_pheader(header)[index];
}

elf32_shdr *elf_section(elf_header *header, int index)
{
    return &elf_sheader(header)[index];
}

char *elf_str_table(elf_header *header)
{
    return (char *)header + elf_section(header, header->e_shstrndx)->sh_offset;
}

void *elf_virt_base(elf_file *file)
{
    return file->virt_base_addr;
}

void *elf_virt_end(elf_file *file)
{
    return file->virt_end_addr;
}

void *elf_phys_base(elf_file *file)
{
    return file->phys_base_addr;
}

void *elf_phys_end(elf_file *file)
{
    return file->phys_end_addr;
}

int elf_validate_loaded(elf_header *header)
{
    bool magic_ok =  elf_valid_signature(header);
    bool class_ok = elf_valid_class(header);
    bool has_pgm_header = elf_has_program_header(header);
    return magic_ok && class_ok && has_pgm_header ? MYOS_ALL_OK : -EINVARG;
}