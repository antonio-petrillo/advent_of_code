/* #define TEST_MODE */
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
  DIRECTION_COUNT,
} Direction;


int index(const Board * const b, int x, int y) {
  return y * b->size + x;
}

char charset_in(char ch, const char *charset) {
  for (const char *test_ch = charset; *test_ch; test_ch++) {
    if (*test_ch == ch) return ch;
  }
  return 0;
}

char char_in_dir(const Board * const b, int x, int y, Direction dir) {
  int _x = x, _y = y;
  switch (dir) {
  case UP: _y--; break;
  case LEFT: _x--; break;
  case DOWN: _y++; break;
  case RIGHT: _x++; break;
  }
  int idx = index(b, _x, _y);
  if (
      ((dir == UP || dir == DOWN) &&
       (idx < 0 || idx >= b->total_size))
      ||
      ((dir == LEFT || dir == RIGHT) &&
       (idx < y * b->size || idx > y * b->size + b->size - 1))
     ) {
    return 0;
  }

  return b->m[idx];
}

char match(const Board * const b, int x, int y, Direction dir, const char *charset) {
  char ch = char_in_dir(b, x, y, dir);
  if (ch == 0) return 0;
  return charset_in(ch, charset);
}

bool place_pieces(Board *b) {
  bool placed = false;

  for (int y = 0; y < b->size; y++) {
    for (int x = 0; x < b->size; x++) {
      char *ch_ptr = &b->m[index(b, x, y)];
      if (*ch_ptr != '.') continue;

      char dirs[DIRECTION_COUNT] = {
        [UP] = char_in_dir(b, x, y, UP),
        [DOWN] = char_in_dir(b, x, y, DOWN),
        [LEFT] = char_in_dir(b, x, y, LEFT),
        [RIGHT] = char_in_dir(b, x, y, RIGHT),
      };

      // flow can pass
      switch (dirs[LEFT]) {
      case '-': case 'F': case 'L':
        if (charset_in(dirs[UP], "|F7")) {
          placed = true;
          *ch_ptr = 'J';
        } else if (charset_in(dirs[RIGHT], "-J7")) {
          placed = true;
          *ch_ptr = '-';
        } else if (charset_in(dirs[DOWN], "|JL")) {
          placed = true;
          *ch_ptr = '7';
        }
        break;
      }

      switch (dirs[UP]) {
      case '|': case 'F': case '7':
        if (charset_in(dirs[RIGHT], "-7J")) {
          placed = true;
          *ch_ptr = 'L';
        } else if (charset_in(dirs[DOWN], "|JL")) {
          placed = true;
          *ch_ptr = '|';
        }
        break;
      }

      switch (dirs[DOWN]) {
      case '|': case 'L': case 'J':
        if (charset_in(dirs[RIGHT], "-J7")) {
          placed = true;
          *ch_ptr = 'F';
        }
        break;
      }

      // flow stuck
      switch (dirs[LEFT]) {
      case '#': case 'J': case '7': case '|': case 0:
        if (charset_in(dirs[UP], "#LJ-") || !dirs[UP]) {
          placed = true;
          *ch_ptr = 'F';
        } else if (charset_in(dirs[RIGHT], "|FL#") || !dirs[RIGHT]) {
          placed = true;
          *ch_ptr = '|';
        } else if (charset_in(dirs[DOWN], "-F7#") || !dirs[DOWN]) {
          placed = true;
          *ch_ptr = 'L';
        }
      }

      switch (dirs[UP]) {
      case '#': case 'L': case 'J': case '-': case 0:
        if (charset_in(dirs[RIGHT], "|#FL") || !dirs[RIGHT]) {
          placed = true;
          *ch_ptr = '7';
        } else if (charset_in(dirs[DOWN], "#7F-") || !dirs[DOWN]) {
          placed = true;
          *ch_ptr = '-';
        }
        break;
      }

      switch (dirs[RIGHT]) {
      case '#': case 'F': case 'L': case '|': case 0:
        if (charset_in(dirs[DOWN], "#F7-") || !dirs[DOWN]) {
          placed = true;
          *ch_ptr = 'J';
        }
        break;
      }
    }
  }

  return placed;
}

uint64_t cost(const Board * const b) {
  uint64_t sum = 0;
  const char * iter = b->m;
  for (int y = 0; y < b->size; y++) {
    for (int x = 0; x < b->size; x++) {
      sum += costs[*iter++] * (y + 1 + x * 1000);
    }
  }
  return sum;
}

bool fill_board(Board *b) {

  return false;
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
    b.m[index(&b, 0, 0)] = 'F';
    b.m[index(&b, b.size - 1, 0)] = '7';
    b.m[index(&b, 0, b.size - 1)] = 'L';
    b.m[index(&b, b.size - 1, b.size - 1)] = 'J';

    while (true) {
      if (!place_pieces(&b)) break;
    }

#ifdef TEST_MODE
    print_board(&b);
#endif

    uint64_t sum = cost(&b);
    SOL1(9, "pcb cost: %zu\n", sum);
  }

  { // part 2
    fill_board(&b);
  }

  return 0;
}
