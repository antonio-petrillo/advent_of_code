#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <string.h>
#include <assert.h>
#include <inttypes.h>
#include <errno.h>
#include <stdarg.h>

#define SOL1(day, fmt, ...) \
  printf("Solution day " #day " part 1: " fmt , __VA_ARGS__)
#define SOL2(day, fmt, ...) \
  printf("Solution day " #day " part 2: " fmt , __VA_ARGS__)

#if defined(_WIN32) || defined(_WIN64)

#define WINDOWS
#define NEWLINE "\r\n"
#define NEWLINE_LEN 2

#else

#define UNIX
#define NEWLINE "\n"
#define NEWLINE_LEN 1

#endif


#define DefArray(T)                             \
  typedef struct {                              \
    bool is_heap_allocated;                     \
    int size;                                   \
    T* arr;                                     \
  } Array_of_##T;

DefArray(char);
DefArray(int);
DefArray(float);

#define Array(T) Array_of_##T
typedef Array_of_char String;

Array(char) read_entire_file(const char *filename) {
  printf("file: %s\n", filename);
  FILE *fp = fopen(filename, "rb");
  if (!fp) {
    fprintf(stderr, "Error fopen: %s", strerror(errno));
    exit(1);
  }

  fseek(fp, 0, SEEK_END);
  long size = ftell(fp);
  rewind(fp);

  char *backing = calloc(size + 1, sizeof(char));
  assert(backing);

  size_t last = fread(backing, 1, (size_t) size, fp);

  fclose(fp);
  backing[last] = 0;

  Array(char) arr = {
    .is_heap_allocated = true,
    .size = size,
    .arr = backing,
  };

  return arr;
}

Array(char) read_input_for_day(int day) {
  assert(day >= 1 && day <= 25);
#ifdef TEST_MODE
  char filename[] = "dayXXtest.txt";
#else
  char filename[] = "dayXX.txt";
#endif
  filename[3] = (day / 10) + '0';
  filename[4] = (day % 10) + '0';
  Array(char) input =  read_entire_file(filename);
#ifdef TEST_MODE
  int size = input.size;
  while (size > 0 && (input.arr[size - 1] == '\n' || input.arr[size - 1] == '\r')) size--;
  printf("test input:\n%.*s\n\n", size, input.arr);
#endif
  return input;
}

Array(char) inline_input(char *str) {
  Array(char) arr = {false, strlen(str) + 1, str};
  return arr;
}

typedef struct { int x, y; } Pos;

typedef struct {
  bool exhausted;
  int index;
  Array(char) lines;
} Line_Iterator;

Line_Iterator init_line_iterator(Array(char) lines) {
  Line_Iterator li = {
    .exhausted = false,
    .lines = lines,
    .index = 0,
  };
  return li;
}

/* NOTE(nto):
 * I assume that the buffer is big enough to hold the data.
 *
 * Maybe I should provide a different API, the line should not be mutated,
 * hence I can return a pointer at line start and set the length into the str.
 * The problem is that I can't set the '\0' at the end because I will
 * overwrite the unreaded data.
 */
bool next_line(Line_Iterator *li, String *str, int max_capacity) {
  assert(!li->exhausted);

  if (li->index >= li->lines.size || li->lines.arr[li->index] == '\0') {
    li->exhausted = true;
    return false;
  }

  const char *start = &li->lines.arr[li->index];
  while (li->index < li->lines.size) {
    char ch = li->lines.arr[li->index++];
    if (ch == '\r' || ch == '\n') {
      break;
    }
  }
  int size = (int)(&li->lines.arr[li->index] - start);
  assert(size <= max_capacity);
  memcpy(str->arr, start, size - 1);
  str->arr[size - 1] = 0;
  str->size = size - 1; // don't count '\0' into size
  return true;
}

int mod(int a, int b) {
  return ((a % b) + b) % b;
}

#define MAX(x, y) ((x) < (y) ? (y) : (x))

DefArray(uint64_t);
typedef Array(uint64_t) Bit_Vector;

#define BIT_VECTOR_MASK 0x3F
#define BIT_VECTOR_SHIFT 6
#define BIT_VECTOR_WORD 64

Bit_Vector make_bit_vector(int num_of_elements) {
  int size = 1 + (num_of_elements / BIT_VECTOR_WORD);
  uint64_t *backing = calloc(size, sizeof(uint64_t));
  assert(backing);
  Bit_Vector bv = {
    .arr = backing,
    .size = num_of_elements,
    .is_heap_allocated = true,
  };
  return bv;
}

void delete_bit_vector(Bit_Vector *bv) {
  assert(bv->is_heap_allocated);
  free(bv->arr);
  bv->arr = NULL;
  bv->size = 0;
  bv->is_heap_allocated = false;
}

void set_bit(Bit_Vector *bv, int index) {
  assert(index < bv->size);
  bv->arr[index >> BIT_VECTOR_SHIFT] |= (((uint64_t) 1) << (index & BIT_VECTOR_MASK));
}

void clear_bit(Bit_Vector *bv, int index) {
  assert(index < bv->size);
  bv->arr[index >> BIT_VECTOR_SHIFT] &= ~(((uint64_t) 1) << (index & BIT_VECTOR_MASK));
}

bool test_bit(Bit_Vector *bv, int index) {
  assert(index < bv->size);
  return (bv->arr[index >> BIT_VECTOR_SHIFT] & (((uint64_t) 1) << (index & BIT_VECTOR_MASK))) != 0;
}
