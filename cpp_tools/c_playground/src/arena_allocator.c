#include "../include/arena_allocator.h"
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>

void *arena_alloc(arena_allocator *aa, size_t n) {
  uintptr_t current = (uintptr_t)(aa->mem + aa->offset);
  uintptr_t align =
      _Alignof(max_align_t); // will usually be 16 on a 64-bit computer
  // rounds up to the next alignment that is a multiple of 16
  uintptr_t aligned = (current + align - 1) & ~(align - 1);

  size_t padding = aligned - current;
  if (aa->cap - aa->offset < padding) {
    return NULL; // doesn't fit
  }

  if (aa->cap - aa->offset - padding < n) {
    return NULL; // doesn't fit
  }

  aa->offset += padding + n;
  return (void *)aligned;
}

arena_allocator *arena_init(size_t cap) {
  arena_allocator *aa = malloc(sizeof(*aa));
  if (!aa)
    return NULL;
  aa->offset = 0;
  aa->cap = cap;
  aa->mem = malloc(sizeof(*aa->mem) * cap);
  if (!aa->mem) {
    free(aa);
    return NULL;
  }

  return aa;
}

void arena_reset(arena_allocator *ptr) { ptr->offset = 0; }

void arena_destroy(arena_allocator *ptr) {
  if (!ptr)
    return;
  free(ptr->mem);
  free(ptr);
}
