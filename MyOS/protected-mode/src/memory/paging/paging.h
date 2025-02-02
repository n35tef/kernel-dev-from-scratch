#ifndef PAGING_H
#define PAGING_H

#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>

#define PAGING_CACHE_DISABLED   0x10
#define PAGING_WRITE_THROUGH    0x08
#define PAGING_ACCESS_FROM_ALL  0x04
#define PAGING_IS_WRITABLE      0x02
#define PAGING_IS_PRESENT       0x01

#define PAGING_TOTAL_ENTRIES_PER_TABLE  1024
#define PAGING_PAGE_SIZE                4096

struct paging_4gb_chunk
{
    uint32_t *directory_entry;
};

struct paging_4gb_chunk *paging_new_4gb(uint8_t flags);
void paging_switch(uint32_t *directory);
void paging_load_directory(uint32_t *directory);
void enable_paging();
uint32_t *paging_4gb_chunk_get_directory(struct paging_4gb_chunk *chunk);
int paging_set(uint32_t *directory, void *virt_addr, uint32_t val);
int paging_get_indexes(void * virtual_address, uint32_t * directory_index_out, \
        uint32_t *table_index_out);
bool paging_is_aligned(void *addr);
#endif