#define TEST_MODE
#include "prelude.c"

typedef struct {
  int size;
  int total_size;
  char *m;
} Board;

void print_board(Board *b) {
  for(int i = 0; i < b->size; i++) {
    printf("%.*s\n", b->size, &b->m[i * b->size]);
  }
  printf("\n");
};

uint8_t costs[0x100] = {
  ['|'] = 2,
  ['-'] = 3,
  ['F'] = 5,
  ['7'] = 7,
  ['L'] = 11,
  ['J'] = 13,
  ['.'] = 0,
  ['#'] = 0,
};

typedef enum {
  UP,
  LEFT,
  DOWN,
  RIGHT,
} Direction;

char charset_in(char ch, const char *charset) {
  for (const char *test_ch = charset; *test_ch; test_ch++) {
    if (*test_ch == ch) return ch;
  }
  return 0;
}

char match(Board *b, int x, int y, Direction dir, const char *charset) {
  int _x = x, _y = y;
  switch (dir) {
  case UP: _y--; break;
  case LEFT: _x--; break;
  case DOWN: _y++; break;
  case RIGHT: _x++; break;
  }
  int idx = _y * b->size + _x;
  if (idx < 0 ||
      idx >= b->total_size ||
      idx < y * b->size ||
      idx > y * b->size + b->size - 1
     ) return 0;

  return charset_in(b->m[idx], charset);
}

int main() {
  String input = read_input_for_day(9);

  Board b = {0};

  { // parse input
    Line_Iterator li = init_line_iterator(input);

    char _buf[256];
    memset(_buf, 0, 256);
    String buf = {
      .is_heap_allocated = false,
      .size = 256,
      .arr = _buf,
    };

    next_line(&li, &buf, 256);
    b.size = buf.size;
    b.total_size = b.size * b.size;
    b.m = xcalloc(b.total_size, sizeof(char));

    char *row = b.m;
    memcpy(row, buf.arr, b.size);
    while (next_line(&li, &buf, 256)) {
      row += b.size;
      memcpy(row, buf.arr, b.size);
    }
  }

  { // part 1
    b.m[0] = 'F';
    b.m[b.size - 1] = '7';
    b.m[(b.size - 1) * b.size] = 'L';
    b.m[(b.size - 1) * b.size + b.size - 1] = 'J';

    print_board(&b);

    uint64_t sum = 0;
    for (int i = 0; i < b.size; i++) {
      for (int j = 0; j < b.size; j++) {
        int pos = i * b.size + j;
        sum += costs[b.m[pos]] * ((i + 1) + j * 1000);
      }
    }
    SOL1(9, "pcb cost: %zu\n", sum);
  }

  return 0;
}
