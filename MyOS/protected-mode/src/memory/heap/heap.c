#include <stdbool.h>
#include "kernel.h"
#include "heap.h"
#include "status.h"
#include "memory.h"

static bool heap_validate_alignment(void *ptr)
{
  return ((unsigned int)ptr % MYOS_HEAP_BLOCK_SIZE) == 0;
}

static int heap_validate_table(void *ptr, void *end, struct heap_table *table)
{
  int res = 0;
  size_t table_size = (size_t)(end - ptr);
  size_t total_blocks = table_size / MYOS_HEAP_BLOCK_SIZE;
  if (table->total != total_blocks) {
    return -EINVARG;
  }

  return res;
}

int heap_create(struct heap* heap, void *ptr, void *end, struct heap_table *table)
{
  int res = 0;

  if (!heap_validate_alignment(ptr) || !heap_validate_alignment(end)) {
    res = -EINVARG;
    goto out;
  }

  memset(heap, 0, sizeof(struct heap));
  heap->start_addr = ptr;
  heap->table = table;

  res = heap_validate_table(ptr, end, table);
  if (res < 0)
    goto out;

  size_t table_size = sizeof(heap_block_table_entry_t) * table->total;
  memset(table->entries, HEAP_BLOCK_TABLE_ENTRY_FREE, table_size);

out:
  return res;
}

static uint32_t heap_align_value_to_upper(uint32_t val)
{
  if ((val % MYOS_HEAP_BLOCK_SIZE) == 0)
    return val;
  // e.g. if 5000 bytes requested we return 8192
  val = (val - (val % MYOS_HEAP_BLOCK_SIZE));
  val += MYOS_HEAP_BLOCK_SIZE;
  
  return val;
}

static int heap_get_entry_type(heap_block_table_entry_t entry)
{
  return entry & 0x0f;
}

int heap_get_start_block(struct heap *heap, uint32_t total_blocks)
{
  struct heap_table* table = heap->table;
  int bc = 0; // current block
  int bs = -1; // block start
  
  for (size_t i=0; i<table->total; i++) {
    if (heap_get_entry_type(table->entries[i]) != HEAP_BLOCK_TABLE_ENTRY_FREE) {
      bc = 0; // current block
      bs = -1; // block start
      continue;
    }
    // if first block
    if (bs == -1) {
      bs = i;
    }
    bc++;
    if (bc == total_blocks)
      break;
  }
  if (bs == -1)
    return -ENOMEM;

  return bs;
}

void *heap_block_to_address(struct heap *heap, int block)
{
  return heap->start_addr + (block * MYOS_HEAP_BLOCK_SIZE);
}

void heap_mark_blocks_taken(struct heap *heap, int start_block, int total_blocks)
{
  int end_block = (start_block + total_blocks) - 1;
  // assert block is in bound ?
  heap_block_table_entry_t entry = HEAP_BLOCK_TABLE_ENTRY_TAKEN | HEAP_BLOCK_IS_FIRST;
  if (total_blocks > 1) {
    entry |= HEAP_BLOCK_HAS_NEXT;
  }
  for (int i = start_block; i <= end_block; i++) {
    heap->table->entries[i] = entry;
    entry = HEAP_BLOCK_TABLE_ENTRY_TAKEN;
    if (i != end_block - 1)
      entry |= HEAP_BLOCK_HAS_NEXT;
  }
}

void *heap_malloc_blocks(struct heap *heap, uint32_t total_blocks)
{
  void * addr = 0;
  int start_block = heap_get_start_block(heap, total_blocks);
  if (start_block < 0)
    return addr;
  addr = heap_block_to_address(heap, start_block);

  // Mark the blocks as taken
  heap_mark_blocks_taken(heap, start_block, total_blocks);

  return addr;
}

int heap_address_to_block(struct heap* heap, void *addr)
{
  return ((int)(addr - heap->start_addr)) / MYOS_HEAP_BLOCK_SIZE;
}

void *heap_malloc(struct heap *heap, size_t size)
{
  size_t aligned_size = heap_align_value_to_upper(size);
  uint32_t total_blocks = aligned_size / MYOS_HEAP_BLOCK_SIZE;

  return heap_malloc_blocks(heap, total_blocks);
}

void heap_mark_blocks_free(struct heap *heap, int starting_block)
{
  struct heap_table *table = heap->table;
  for (size_t i = starting_block; i < table->total; i++) {
    heap_block_table_entry_t entry = table->entries[i];
    table->entries[i] = HEAP_BLOCK_TABLE_ENTRY_FREE;
    if (!(entry & HEAP_BLOCK_HAS_NEXT))
      break;
  }
}

void heap_free(struct heap *heap, void *ptr)
{
  heap_mark_blocks_free(heap, heap_address_to_block(heap, ptr));
}

