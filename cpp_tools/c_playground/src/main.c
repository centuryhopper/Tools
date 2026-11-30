#include <inttypes.h>
#include <stdbool.h>
#include <stdio.h>
#include <sys/stat.h>
// #include <stdlib.h>
// #include <math.h>
#include "../include/arena_allocator.h"
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#define ROWS 4
#define COLS 5

int get(int *a, int i, int j) {
  if (i >= 0 && i < ROWS && j >= 0 && j < COLS) {
    return a[i * COLS + j];
  }

  return INT32_MIN;
}

/*
 *xmake f -c
xmake project -k compile_commands --lsp=clangd

 *
 * */
int main(int argc, char **argv) {

  arena_allocator *a = arena_init(1024);
  if (!a) {
    perror("arena init failed");
    return 1;
  }

  // size_t align = alignof(max_align_t);
  // printf("align: %zu\n", align);

  size_t rows = ROWS, cols = COLS;
  int *grid = arena_alloc(a, rows * cols * sizeof(int));
  if (!grid) {
    fprintf(stderr, "arena out of space\n");
    arena_destroy(a);
    return 1;
  }

  // overflow guard for rows * cols * sizeof(int)
  if (cols > SIZE_MAX / sizeof(int) || rows > SIZE_MAX / (cols * sizeof(int))) {
    fprintf(stderr, "grid too large\n");
    arena_destroy(a);
    return 1;
  }

  // fill: value encodes its position (row 2, col 3 -> 23)
  for (size_t r = 0; r < rows; r++)
    for (size_t c = 0; c < cols; c++)
      grid[r * cols + c] = (int)(r * 10 + c);

  // print
  for (size_t r = 0; r < rows; r++) {
    for (size_t c = 0; c < cols; c++)
      printf("%3d ", grid[r * cols + c]);
    printf("\n");
  }

  printf("arena used: %zu / %zu bytes\n", a->offset, a->cap);

  arena_destroy(a);

  // const char input[] = "hello";
  // size_t size = strlen(input) + 1;
  // char output[size];
  //
  // // printf("BEFORE:\n input: %s, input size: %zu ||| output: %s, output
  // size:
  // // "
  // //        "%zu\n",
  // //        input, strlen(input), output, size);
  //
  // test_str(output, input, size);
  //
  // printf("AFTER:\n input: %s, input size: %zu ||| output: %s, output size: "
  //        "%zu\n",
  //        input, strlen(input), output, strlen(output));

  return 0;
}
