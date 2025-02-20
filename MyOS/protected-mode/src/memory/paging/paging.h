#ifndef PAGING_H
#define PAGING_H

#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>

#include "paging.h"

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
void paging_switch(struct paging_4gb_chunk *directory);
void paging_load_directory(uint32_t *directory);
void enable_paging();
uint32_t *paging_4gb_chunk_get_directory(struct paging_4gb_chunk *chunk);
void paging_free_4gb(struct paging_4gb_chunk *chunk);

int paging_set(uint32_t *directory, void *virt_addr, uint32_t val);
uint32_t paging_get(uint32_t *dir, void *virt);

void *paging_get_phys_addr(uint32_t *dir, void *virt);

bool paging_is_aligned(void *addr);
void *paging_align_address(void *ptr);
void *paging_align_to_lower_page(void *addr);

int paging_map(struct paging_4gb_chunk *dir, void *virt, void *phys, int flags);
int paging_map_range(struct paging_4gb_chunk *dir, void *virt, void *phys, int count, int flags);
int paging_map_to(struct paging_4gb_chunk *dir, void *virt, void *phys, void *phys_end, int flags);

#endif