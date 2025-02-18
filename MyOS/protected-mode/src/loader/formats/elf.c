#include "elf.h"

void *elf_get_entry_ptr(elf_header *elf_header)
{
    return (void *)elf_header->e_entry;
}

uint32_t elf_get_entry(elf_header *elf_header)
{
    return elf_header->e_entry;
}