#ifndef HEAP_H
#define HEAP_H

#include "config.h"
#include <stdint.h>
#include <stddef.h>

#define HEAP_BLOCK_TABLE_ENTRY_TAKEN 0x01
#define HEAP_BLOCK_TABLE_ENTRY_FREE 0x00

#define HEAP_BLOCK_HAS_NEXT 0x80
#define HEAP_BLOCK_IS_FIRST 0x40

typedef unsigned char heap_block_table_entry_t;

struct heap_table
{
  heap_block_table_entry_t *entries;
  size_t total;
};

struct heap
{
  struct heap_table *table;
  void *start_addr;
};

int heap_create(struct heap* heap, void *ptr, void *end, \
    struct heap_table *table);

void *heap_malloc(struct heap *heap, size_t size);
void heap_free(struct heap *heap, void *ptr);


#endif
