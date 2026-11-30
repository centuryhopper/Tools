#pragma once
#ifndef ARENA_ALLOCATOR_H
#define ARENA_ALLOCATOR_H

#include <stddef.h>
// a pointer to the start of the backing buffer
// the total capacity
// the current offset (how much is used)
typedef struct arena_allocator {
  char *mem;
  size_t offset;
  size_t cap;
} arena_allocator;
/*
  init: set up from a buffer or a capacity
  alloc: take a size and return a pointer, or NULL when full
  alloc with alignment: the general version, with plain alloc calling it using a
  default alignment reset: set the offset back to zero, keeping the memory
  destroy/release: free the backing memory if the arena owns it

 */

arena_allocator *arena_init(size_t cap);
void *arena_alloc(arena_allocator *ptr, size_t n);
void arena_reset(arena_allocator *ptr);
void arena_destroy(arena_allocator *ptr);

#endif
