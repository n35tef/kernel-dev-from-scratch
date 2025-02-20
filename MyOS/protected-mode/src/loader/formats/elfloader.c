#include <stdbool.h>
#include "file.h"
#include "elfloader.h"
#include "status.h"
#include "memory.h"
#include "kheap.h"
#include "myos_string.h"
#include "paging.h"
#include "kernel.h"
#include "config.h"

const char elf_signature[] = {0x7f, 'E', 'L', 'F'};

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

void *elf_memory_get(elf_file *file)
{
    return file->elf_memory;
}

elf_header *elf_header_get(elf_file *file)
{
    return file->elf_memory;
}

elf32_shdr *elf_sheader_get(elf_header *header)
{
    return (elf32_shdr*)((int)header + header->e_shoff);
}

elf32_phdr *elf_pheader(elf_header *header)
{
    if (!header->e_phoff)
        return 0;
    return (elf32_phdr *)((int)header + header->e_phoff);
}

elf32_phdr *elf_program_header_get(elf_header *header, int index)
{
    return &elf_pheader(header)[index];
}

elf32_shdr *elf_section_get(elf_header *header, int index)
{
    return &elf_sheader_get(header)[index];
}

void *elf_phdr_phys_address(elf_file *file, elf32_phdr *phdr)
{
    return elf_memory_get(file)+phdr->p_offset;
}

char *elf_str_table(elf_header *header)
{
    return (char *)header + elf_section_get(header, header->e_shstrndx)->sh_offset;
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
    bool is_executable = elf_is_executable(header);
    return (magic_ok && class_ok && has_pgm_header && is_executable) ? \
            MYOS_ALL_OK : -EINVARG;
}

int elf_process_phdr_pt_load(elf_file *elf_file, elf32_phdr *phdr)
{
    if ((elf_file->virt_base_addr >= (void *)phdr->p_vaddr) ||
        (elf_file->virt_base_addr == 0)) {
            elf_file->virt_base_addr = (void *)phdr->p_vaddr;
            elf_file->phys_base_addr = elf_memory_get(elf_file) + phdr->p_offset;
    }

    unsigned int end_va = phdr->p_vaddr + phdr->p_filesz;
    if ((elf_file->virt_end_addr <= (void *)end_va) || 
        (elf_file->virt_end_addr == 0)) {
            elf_file->virt_end_addr = (void *)end_va;
            elf_file->phys_end_addr = \
                    elf_memory_get(elf_file) + phdr->p_offset + phdr->p_filesz;
    }
    return 0;
}

int elf_process_pheader(elf_file *elf_file, elf32_phdr *phdr)
{
    int res = 0;
    switch(phdr->p_type) {
        case PT_LOAD:
            res = elf_process_phdr_pt_load(elf_file, phdr);
            break;
        default:
            break;

    }
    return res;
}

int elf_process_pheaders(elf_file *elf_file)
{
    int res = 0;
    elf_header *header = elf_header_get(elf_file);
    for (int i = 0; i < header->e_phnum; i++) {
        elf32_phdr *phdr = elf_program_header_get(header, i);
        res = elf_process_pheader(elf_file, phdr);
        if (res < 0)
            break;
    }
    return res;
}

int elf_process_loaded(elf_file *elf_file)
{
    int res = 0;
    elf_header *header = elf_header_get(elf_file);
    res = elf_validate_loaded(header);
    if (res < 0)
        goto out;
    res = elf_process_pheaders(elf_file);
    if (res < 0)
        goto out;
out:
    return res;
}

elf_file* elf_file_new()
{
    return (elf_file*)kzalloc(sizeof(elf_file));
}

void elf_file_free(elf_file* ef)
{
    if (ef->elf_memory) {
        kfree(ef->elf_memory);
    }
    kfree(ef);
}

int elf_load(const char *filename, elf_file **file_out)
{
    elf_file *ef = elf_file_new();
    int fd = 0;
    int res = fopen(filename, "r");
    if (res <= 0) {
        res = -EIO;
        goto out;
    }
    fd = res;
    struct file_stat stat;
    res = fstat(fd, &stat);
    if (res < 0) {
        // res = -EIO;
        goto out;
    }
    ef->elf_memory = kzalloc(stat.filesize);
    res = fread(ef->elf_memory, stat.filesize, 1, fd);
    if (res < 0)
        goto out;
    res = elf_process_loaded(ef);
    if (res < 0) {
        // res = -EIO;
        goto out;
    }
    *file_out = ef;
out:
    if(res < 0)
        elf_file_free(ef);
    fclose(fd);
    return res;
}

void elf_close(elf_file *elf_file)
{
    if (!elf_file)
        return;
    kfree(elf_file->elf_memory);
    kfree(elf_file);
}