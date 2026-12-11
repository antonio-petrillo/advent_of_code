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
  DIRECTION_COUNT,
} Direction;


int board_index(const Board * const b, int x, int y) {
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
  int idx = board_index(b, _x, _y);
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

bool update_pos(Board *b, int x, int y) {
  char *ch_ptr = &b->m[board_index(b, x, y)];
  if (*ch_ptr != '.') return false;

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
      *ch_ptr = 'J';
      return true;
    } else if (charset_in(dirs[RIGHT], "-J7")) {
      *ch_ptr = '-';
      return true;
    } else if (charset_in(dirs[DOWN], "|JL")) {
      *ch_ptr = '7';
      return true;
    }
    break;
  }

  switch (dirs[UP]) {
  case '|': case 'F': case '7':
    if (charset_in(dirs[RIGHT], "-7J")) {
      *ch_ptr = 'L';
      return true;
    } else if (charset_in(dirs[DOWN], "|JL")) {
      *ch_ptr = '|';
      return true;
    }
    break;
  }

  switch (dirs[DOWN]) {
  case '|': case 'L': case 'J':
    if (charset_in(dirs[RIGHT], "-J7")) {
      *ch_ptr = 'F';
      return true;
    }
    break;
  }

  // flow stuck
  switch (dirs[LEFT]) {
  case '#': case 'J': case '7': case '|': case 0:
    if (charset_in(dirs[UP], "#LJ-") || !dirs[UP]) {
      *ch_ptr = 'F';
      return true;
    } else if (charset_in(dirs[RIGHT], "|FL#") || !dirs[RIGHT]) {
      *ch_ptr = '|';
      return true;
    } else if (charset_in(dirs[DOWN], "-F7#") || !dirs[DOWN]) {
      *ch_ptr = 'L';
      return true;
    }
  }

  switch (dirs[UP]) {
  case '#': case 'L': case 'J': case '-': case 0:
    if (charset_in(dirs[RIGHT], "|#FL") || !dirs[RIGHT]) {
      *ch_ptr = '7';
      return true;
    } else if (charset_in(dirs[DOWN], "#7F-") || !dirs[DOWN]) {
      *ch_ptr = '-';
      return true;
    }
    break;
  }

  switch (dirs[RIGHT]) {
  case '#': case 'F': case 'L': case '|': case 0:
    if (charset_in(dirs[DOWN], "#F7-") || !dirs[DOWN]) {
      *ch_ptr = 'J';
      return true;
    }
    break;
  }
  return false;
}

bool place_pieces(Board *b) {
  bool placed = false;
  for (int y = 0; y < b->size; y++) {
    for (int x = 0; x < b->size; x++) {
      placed |= update_pos(b, x, y);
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

typedef struct {
  Pos key;
  bool value;
} Seen;

const char *compatibles[0x100] = {
  ['L'] = "-7J",
  ['J'] = "7|"
};

bool is_valid_placing(Board *b, int x, int y) {
#define CHK_DIR(_dir, _charset) charset_in(char_in_dir(b, x, y, (_dir)), (_charset))
#define CHK_LEFT CHK_DIR(LEFT, "-FL.")
#define CHK_RIGHT CHK_DIR(RIGHT, "-J7.")
#define CHK_UP CHK_DIR(UP, "-F7.")
#define CHK_DOWN CHK_DIR(DOWN, "|JL.")
  bool ok = false;
  char ch = b->m[board_index(b, x, y)];
  switch (ch) {
  case 'L': ok = CHK_UP && CHK_RIGHT; break;
  case 'J': ok = CHK_UP && CHK_LEFT; break;
  case 'F': ok  = CHK_RIGHT && CHK_DOWN; break;
  case '7': ok = CHK_LEFT && CHK_DOWN; break;
  case '|': ok = CHK_UP && CHK_DOWN; break;
  case '-': ok = CHK_LEFT && CHK_RIGHT; break;

  default:
    printf("Unexpected character in '%s' => %c\n", __func__, ch);
    exit(1);
    break;
  }
  return ok;
#undef CHK_DIR
#undef CHK_LEFT
#undef CHK_RIGHT
#undef CHK_UP
#undef CHK_DOWN
}

bool fill_island(Board *b, Array(Pos) *missing, int idx) {
  if (idx >= missing->size) {
    for (int i = 0; i < missing->size; i++) {
      Pos pos = missing->arr[i];
      if (!is_valid_placing(b, pos.x, pos.y)) return false;
    }
    return true;
  }

  Pos pos = missing->arr[idx];
  int board_idx = board_index(b, pos.x, pos.y);
  for (char *ch = "-|F7JL"; *ch; ch++) {
    b->m[board_idx] = *ch;
    if (!is_valid_placing(b, pos.x, pos.y)) {
      b->m[board_idx] = '.';
      continue;
    }

    if (fill_island(b, missing, idx + 1)) {
      return true;
    }
  }
}

void fill_board(Board *b) {
  Pos *queue = NULL;

  int count = 0;
  for (int y = 0; y < b->size; y++) {
    for (int x = 0; x < b->size; x++) {
      int idx = board_index(b, x, y);
      if (b->m[idx] != '.') { continue; }

      queue_clear(queue);
      Pos start = (Pos){.x = x, .y = y};
      queue_push(queue, start);

      Seen *seen = NULL;
      hmput(seen, start, true);

      while (!queue_is_empty(queue)) {
        Pos src = queue_pop(queue);

        for (int dir = 0; dir < DIRECTION_COUNT; dir++) {
          if (char_in_dir(b, src.x, src.y, dir) != '.') { continue; }

          Pos dst = src;
          switch (dir) {
          case UP: dst.y--; break;
          case DOWN: dst.y++; break;
          case LEFT: dst.x--; break;
          case RIGHT: dst.x++; break;
          }
          if (hmgeti(seen, dst) >= 0) { continue; }
          hmput(seen, dst, true);
          queue_push(queue, dst);
        }
      }

      Array(Pos) missing = {
        .is_heap_allocated = true,
        .size = hmlen(seen),
      };

      missing.arr = xmalloc(missing.size * sizeof(Pos));
      for (int i = 0; i < hmlen(seen); i++) {
        missing.arr[i] = seen[i].key;
      }

      hmfree(seen);

      fill_island(b, &missing, 0);

      free(missing.arr);
    }
  }

  queue_free(queue);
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
    b.m[board_index(&b, 0, 0)] = 'F';
    b.m[board_index(&b, b.size - 1, 0)] = '7';
    b.m[board_index(&b, 0, b.size - 1)] = 'L';
    b.m[board_index(&b, b.size - 1, b.size - 1)] = 'J';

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

#ifdef TEST_MODE
    print_board(&b);
#endif
  }

  return 0;
}
