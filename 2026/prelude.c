#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <string.h>
#include <assert.h>
#include <inttypes.h>
#include <errno.h>
#include <stdarg.h>
#include <limits.h>
#include <math.h>

#define STB_DS_IMPLEMENTATION
#include "deps/stb_ds.h"

void *xcalloc(size_t num_elems, size_t elem_size) {
  void *ptr = calloc(num_elems, elem_size);
  if (!ptr) {
    perror("xcalloc failed");
    exit(1);
  }
  return ptr;
}

void *xrealloc(void *ptr, size_t num_bytes) {
  ptr = realloc(ptr, num_bytes);
  if (!ptr) {
    perror("xrealloc failed");
    exit(1);
  }
  return ptr;
}

void *xmalloc(size_t num_bytes) {
  void *ptr = malloc(num_bytes);
  if (!ptr) {
    perror("xmalloc failed");
    exit(1);
  }
  return ptr;
}

#define SOL1(day, fmt, ...) \
  printf("Solution day " #day " part 1: " fmt , __VA_ARGS__)
#define SOL2(day, fmt, ...) \
  printf("Solution day " #day " part 2: " fmt , __VA_ARGS__)

#if defined(_WIN32) || defined(_WIN64)

#define WINDOWS
#define NEWLINE "\r\n"
#define NEWLINE_LEN 2

char *strndup(const char *s, size_t n) {
  char *res = xcalloc(n + 1, sizeof(char));
  for (int i = 0; i < n; i++) {
    res[i] = s[i];
  }
  res[n] = 0;
  return res;
}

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

#define ArrayDel(Arr, idx) do {                 \
    assert((Arr).size > 0);                     \
    (Arr).arr[(idx)] = (Arr).arr[--(Arr).size]; \
  } while (0)

#define ArrayRefDel(Arr, idx) do {                      \
    assert((Arr)->size > 0);                            \
    (Arr)->arr[(idx)] = (Arr)->arr[--(Arr)->size];      \
  } while (0)

DefArray(char);
DefArray(int);
DefArray(float);

#define Array(T) Array_of_##T
typedef Array_of_char String;

String string_view(String str, int from, int to) {
  assert(from < to);
  assert(from >= 0 && from <= str.size && to <= str.size);
  String res = {
    .is_heap_allocated = str.is_heap_allocated,
    .size = to - from,
    .arr = str.arr + from,
  };
  return res;
}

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

  char *backing = xcalloc(size + 1, sizeof(char));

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

String inline_input(char *str) {
  Array(char) arr = {false, strlen(str) + 1, str};
  return arr;
}

typedef struct { int x, y; } Pos;

DefArray(Pos);

Pos sum_pos(Pos p1, Pos p2) {
  Pos res = {
    .x = p1.x + p2.x,
    .y = p1.y + p2.y,
  };
  return res;
}

typedef struct {
  bool exhausted;
  int index;
  String lines;
} Line_Iterator;

Line_Iterator init_line_iterator(String lines) {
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
    if (ch == '\r'){
      li->index++;
      ch = li->lines.arr[li->index++];
    }
    if (ch == '\n') {
      li->index++;
      break;
    }
  }
#if defined(WINDOWS)
  int size = (int)(&li->lines.arr[li->index] - start - 1);
#else
  int size = (int)(&li->lines.arr[li->index] - start);
#endif
  assert(size <= max_capacity);
  memcpy(str->arr, start, size - 1);
  str->arr[size - 1] = 0;
  str->size = size - 1; // don't count '\0' into size
  return true;
}

int mod(int a, int b) {
  return ((a % b) + b) % b;
}

// NOTE(nto): is like doing 2 complement but reversing the order of the operations
int iabs(int n) {
  int mask = n >> (sizeof(int) * 8 - 1);
  return (n ^ mask) - mask;
}

int parse_int_from_string(String *str) {
  int sign = 1, start = 0, res = 0;
  for (; start < str->size; start++) {
    char ch = str->arr[start];
    assert(ch >= '0' && ch <= '9' || ch == '-' || ch == '+');

    if (ch >= '0' && ch <= '9') {
      break;
    }

    if (ch == '-')
      sign *= -1;
  }
  assert(start < str->size);
  for (int i = start; i < str->size; i++) {
    char ch = str->arr[i];
    assert(ch >= '0' && ch <= '9');
    res = res * 10 + (ch - '0');
  }
  return sign * res;
}

#define MAX(x, y) ((x) >= (y) ? (x) : (y))
#define MIN(x, y) ((x) <= (y) ? (x) : (y))
#define CLAMP_MAX(x, max) MIN((x), (max))
#define CLAMP_MIN(x, min) MAX((x), (min))
#define CLAMP(x, min, max) MAX(MIN((x), (max)), (min))

DefArray(uint64_t);
typedef Array(uint64_t) Bit_Vector;

#define BIT_VECTOR_MASK 0x3F
#define BIT_VECTOR_SHIFT 6
#define BIT_VECTOR_WORD 64

Bit_Vector make_bit_vector(int num_of_elements) {
  int size = 1 + (num_of_elements / BIT_VECTOR_WORD);
  uint64_t *backing = xcalloc(size, sizeof(uint64_t));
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


/* NOTE(nto):
 * I tried to avoid dynamic data structures up until day 06 but I can't came up with a strategy to predict
 * how many adjacents and number ther could be.
 */
typedef struct Buf_Hdr {
  int len; // used in dynamic array + stack
  int cap;
  int head_idx; // used in a queue
  char buf[];
} Buf_Hdr;

#define buf__hdr(b) ((Buf_Hdr *)((char *)(b) - offsetof(Buf_Hdr, buf)))

#define buf_len(b) ((b) ? buf__hdr(b)->len : 0)
#define buf_cap(b) ((b) ? buf__hdr(b)->cap : 0)
#define buf_head_idx(b) ((b) ? buf__hdr(b)->head_idx : 0)
#define buf_end(b) ((b) + buf_len(b))
#define buf_sizeof(b) ((b) ? buf_len(b)*sizeof(*b) : 0)

#define buf_free(b) ((b) ? (free(buf__hdr(b)), (b) = NULL) : 0)
#define buf_fit(b, n) ((n) <= buf_cap(b) ? 0 : ((b) = buf__grow((b), (n), sizeof(*(b)))))
#define buf_push(b, ...) (buf_fit((b), 1 + buf_len(b)), (b)[buf__hdr(b)->len++] = (__VA_ARGS__))
#define buf_clear(b) ((b) ? buf__hdr(b)->len = 0 : 0)

void *buf__grow(const void *buf, int new_len, int elem_size) {
  assert(buf_cap(buf) <= (SIZE_MAX - 1) / 2);
  int new_cap = CLAMP_MIN(2 * buf_cap(buf), MAX(new_len, 16));
  assert(new_len <= new_cap);
  assert(new_cap <= (SIZE_MAX - offsetof(Buf_Hdr, buf)) / elem_size);
  int new_size = offsetof(Buf_Hdr, buf) + new_cap*elem_size;
  Buf_Hdr *new_hdr;
  if (buf) {
    new_hdr = xrealloc(buf__hdr(buf), new_size);

    if (new_hdr->head_idx > 0) {
      int last_idx = new_hdr->len - new_hdr->head_idx;
      memmove(new_hdr->buf,
              new_hdr->buf + new_hdr->head_idx * elem_size,
              last_idx * elem_size);
      new_hdr->head_idx = 0;
      new_hdr->len = last_idx;
    }


  } else {
    new_hdr = xmalloc(new_size);
    new_hdr->len = 0;
    new_hdr->head_idx = 0;
  }
  new_hdr->cap = new_cap;
  return new_hdr->buf;
}

void buf__queue_pack(void *buf, int elem_size) {
  if (!buf) return;

  Buf_Hdr *h = buf__hdr(buf);

  if (h->head_idx >= h->len) {
    h->len = 0;
    h->head_idx = 0;
  } else if (h->len >= h->cap && h->head_idx * 2 >= h->len) {
    memmove(h->buf, h->buf + h->head_idx * elem_size,
            (h->len - h->head_idx) * elem_size);
    h->len -= h->head_idx;
    h->head_idx = 0;
  }
}

#define stack_is_empty(s) (buf_len(s) == 0)
#define stack_top(s) (assert(!stack_is_empty(s)), (s)[buf_len(s)->len - 1])
#define stack_pop(s) (assert(!stack_is_empty(s)), (s)[--buf__hdr(s)->len])
#define stack_len buf_len
#define stack_clear buf_clean
#define stack_push buf_push
#define stack_free buf_free

#define queue_len(q) (buf_len(q) - buf_head_idx(q))
#define queue_is_empty(q) (queue_len(q) == 0)
#define queue_head(q) (assert(!queue_is_empty(q)), (q)[buf_head_idx(q)])
#define queue_tail(q) (assert(!queue_is_empty(q)), (q)[buf_len(q) - 1])
#define queue_enqueue(q, ...) (buf__queue_pack((q), (sizeof(*(q)))), buf_push((q), __VA_ARGS__))
#define queue_dequeue(q) (assert(!queue_is_empty(q)), (q)[buf__hdr(q)->head_idx++])
#define queue_begin(q) ((q) + buf_head_idx(q))
#define queue_clear(q) ((q) ? (buf__hdr(q)->len = 0, buf__hdr(q)->head_idx = 0) : 0)
#define queue_free buf_free

#define queue_push queue_enqueue
#define queue_pop queue_dequeue
