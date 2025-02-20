#include "paging.h"
#include "kheap.h"
#include "status.h"

static uint32_t *current_directory = 0;

struct paging_4gb_chunk *paging_new_4gb(uint8_t flags)
{
    int offset = 0;
    size_t sz = sizeof(uint32_t) * PAGING_TOTAL_ENTRIES_PER_TABLE;
    uint32_t *directory = kzalloc(sz);
    for (int i = 0; i < PAGING_TOTAL_ENTRIES_PER_TABLE; i++) {
        uint32_t *entry = kzalloc(sz);
        for (int b = 0; b < PAGING_TOTAL_ENTRIES_PER_TABLE; b++) {
            entry[b] = (offset + (b * PAGING_PAGE_SIZE)) | flags;
        }
        offset += (PAGING_TOTAL_ENTRIES_PER_TABLE * PAGING_PAGE_SIZE);
        directory[i] = (uint32_t)entry | flags | PAGING_IS_WRITABLE;

    }

    struct paging_4gb_chunk *chunk_4gb = kzalloc(sizeof(struct paging_4gb_chunk));
    chunk_4gb->directory_entry = directory;

    return chunk_4gb;
}

void paging_switch(struct paging_4gb_chunk *chunk)
{
    paging_load_directory(chunk->directory_entry);
    current_directory = chunk->directory_entry;
}

void paging_free_4gb(struct paging_4gb_chunk *chunk)
{
    for (int i=0; i<1024; i++) {
        uint32_t entry = chunk->directory_entry[i];
        uint32_t *table = (uint32_t *)(entry & 0xfffff000);
        kfree(table);
    }
    kfree(chunk->directory_entry);
    kfree(chunk);
}

uint32_t *paging_4gb_chunk_get_directory(struct paging_4gb_chunk *chunk)
{
    return chunk->directory_entry;
}

bool paging_is_aligned(void *addr)
{
    return ((uint32_t)addr % PAGING_PAGE_SIZE) == 0;
}
int paging_get_indexes(void *virtual_address, uint32_t *directory_index_out, \
        uint32_t *table_index_out)
{
    int res = 0;
    if (!paging_is_aligned(virtual_address)) {
        return -EINVARG;
    }

    uint32_t entries = (PAGING_TOTAL_ENTRIES_PER_TABLE * PAGING_PAGE_SIZE);
    *directory_index_out = ((uint32_t)virtual_address / entries);
    *table_index_out = ((uint32_t) virtual_address % entries) / PAGING_PAGE_SIZE;

    return res;
}

void *paging_align_address(void *ptr)
{
    if(paging_is_aligned(ptr))
        return ptr;
    return (void *)(uint32_t)ptr + PAGING_PAGE_SIZE - (uint32_t)ptr % PAGING_PAGE_SIZE;
}

void *paging_align_to_lower_page(void *addr)
{
    uint32_t a = (uint32_t)addr;
    a -= (a % PAGING_PAGE_SIZE);
    return (void *)a;

}

int paging_map(struct paging_4gb_chunk *dir, void *virt, void *phys, int flags)
{
    if (!(paging_is_aligned(virt) && paging_is_aligned(phys)))
        return -EINVARG;

    return paging_set(dir->directory_entry, virt, (uint32_t)phys | flags);
}

int paging_map_range(struct paging_4gb_chunk *dir, void *virt, void *phys, int count, int flags)
{
    int res = 0;
    for (int i = 0; i < count; i++) {
        res = paging_map(dir, virt, phys, flags);
        if (res < 0)
            break;
        virt += PAGING_PAGE_SIZE;
        phys += PAGING_PAGE_SIZE;
    }
    return res;
}

int paging_map_to(struct paging_4gb_chunk *dir, void *virt, void *phys, void *phys_end, int flags)
{
    int res = 0;
    if (!(paging_is_aligned(virt) && paging_is_aligned(phys) \
            && paging_is_aligned(phys_end)) || ((uint32_t)phys_end < (uint32_t)phys))
        return -EINVARG;

    uint32_t total_bytes = phys_end - phys;
    int total_pages = total_bytes / PAGING_PAGE_SIZE;
    res = paging_map_range(dir, virt, phys, total_pages, flags);

    return res;
    
}

int paging_set(uint32_t *directory, void *virt_addr, uint32_t val)
{
    if (!paging_is_aligned(virt_addr)) {
        return -EINVARG;
    }
    uint32_t directory_index = 0;
    uint32_t table_index = 0;

    int res = paging_get_indexes(virt_addr, &directory_index, &table_index);
    if (res < 0)
        return res;
    uint32_t entry = directory[directory_index];
    // wiki.osdev.org/paging for bit numbers
    uint32_t *table = (uint32_t *)(entry & 0xfffff000);
    table[table_index] = val;

    return 0;
}

uint32_t paging_get(uint32_t *dir, void *virt)
{
    uint32_t directory_index = 0;
    uint32_t table_index = 0;
    paging_get_indexes(virt, &directory_index, &table_index);
    uint32_t entry = dir[directory_index];
    uint32_t *table = (uint32_t *)(entry & 0xfffff000);
    return table[table_index];
}

void *paging_get_phys_addr(uint32_t *dir, void *virt)
{
    void *virt_addr_new = (void *)paging_align_to_lower_page(virt);
    void *diff = (void *)(uint32_t)virt - (uint32_t)virt_addr_new;
    return (void *)((paging_get(dir, virt_addr_new) & 0xfffff000) + diff);
}