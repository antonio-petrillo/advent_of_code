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
  DOWN,
  LEFT,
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

bool valid_piece(Board *b, Pos pos, char ch) {
  bool ok = false;
  int x = pos.x, y = pos.y;

  char dirs[DIRECTION_COUNT] = {
    [UP] = char_in_dir(b, x, y, UP),
    [DOWN] = char_in_dir(b, x, y, DOWN),
    [LEFT] = char_in_dir(b, x, y, LEFT),
    [RIGHT] = char_in_dir(b, x, y, RIGHT),
  };

  switch (ch) {
  case '|':
    ok = (charset_in(dirs[UP], "|F7.") &&
          charset_in(dirs[DOWN], "|JL.") &&
          !charset_in(dirs[LEFT], "-FL") &&
          !charset_in(dirs[RIGHT], "-J7"));
    break;
  case '-':
    ok = (!charset_in(dirs[UP], "|F7") &&
          !charset_in(dirs[DOWN], "|JL") &&
          charset_in(dirs[LEFT], "-FL.") &&
          charset_in(dirs[RIGHT], "-J7."));
    break;
  case 'J':
    ok = (charset_in(dirs[UP], "|F7.") &&
          !charset_in(dirs[DOWN], "|JL") &&
          charset_in(dirs[LEFT], "-FL.") &&
          !charset_in(dirs[RIGHT], "-J7"));
    break;
  case 'F':
    ok = (!charset_in(dirs[UP], "|F7") &&
          charset_in(dirs[DOWN], "|JL.") &&
          !charset_in(dirs[LEFT], "-FL") &&
          charset_in(dirs[RIGHT], "-J7."));
    break;
  case 'L':
    ok = (charset_in(dirs[UP], "|F7.") &&
          !charset_in(dirs[DOWN], "|JL") &&
          !charset_in(dirs[LEFT], "-FL") &&
          charset_in(dirs[RIGHT], "-J7."));
    break;
  case '7':
    ok = (!charset_in(dirs[UP], "|F7") &&
          charset_in(dirs[DOWN], "|JL.") &&
          charset_in(dirs[LEFT], "-FL.") &&
          !charset_in(dirs[RIGHT], "-J7"));
    break;
  default:
    fprintf(stderr, "Can't validate char '%c' (at %d, %d) in %s fn\n",
            ch, x, y, __func__);
    exit(1);
  }

  return ok;
}

bool can_connect(char ch, Direction dir) {
  bool ok = false;
  switch (ch) {
  case '|': ok = dir == UP || dir == DOWN; break;
  case '-': ok = dir == LEFT || dir == RIGHT; break;
  case 'F': ok = dir == DOWN || dir == RIGHT; break;
  case 'J': ok = dir == UP || dir == LEFT; break;
  case 'L': ok = dir == UP || dir == RIGHT; break;
  case '7': ok = dir == DOWN || dir == LEFT; break;
  }
  return ok;
}

Direction opposite(Direction dir) {
  switch (dir) {
  case UP: return DOWN;
  case DOWN: return UP;
  case RIGHT: return LEFT;
  case LEFT: return RIGHT;
  }
  exit(1);
}


int has_cycle(const Board *b, Pos start) {
  Direction dir = 0;
  char start_ch = b->m[board_index(b, start.x, start.y)];

  while (!can_connect(start_ch, dir)) {
    dir++;
  }
  Pos curr = start;
  int len = 0;
  while (true) { // NOTE(nto): I know I will find a cycle or an exit for a missplaced piece
    switch (dir) {
    case UP:
      curr.y--;
      break;
    case DOWN:
      curr.y++;
      break;
    case LEFT:
      curr.x--;
      break;
    case RIGHT:
      curr.x++;
      break;
    }

    if (curr.x < 0 || curr.y < 0 || curr.x >= b->size || curr.y >= b->size) {
      return 0;
    }

    Direction back = opposite(dir);
    char ch = b->m[board_index(b, curr.x, curr.y)];
    if (!can_connect(ch, back)) return 0;

    len++;

    if (curr.x == start.x && curr.y == start.y) {
      return len;
    }

    dir = 0;
    while (dir == back || !can_connect(ch, dir)) {
      dir++;
    }
  }
  return 0;
}

bool fill_missing(Board *b, Pos *missing, int idx, int loop_size) {
  if (idx >= buf_len(missing)) return true;

  Pos pos = missing[idx];
  int pos_idx = board_index(b, pos.x, pos.y);

  for (const char *ch = "-|F7LJ"; *ch; ch++) {
    if (!valid_piece(b, pos, *ch)) continue;

    b->m[pos_idx] = *ch;
    int n = has_cycle(b, pos);
    if ((n == 0 || n == loop_size) &&
        fill_missing(b, missing, idx + 1, loop_size)
       ) {
      return true;
    }
    b->m[pos_idx] = '.';
  }
  return false;
}

void fill_board(Board *b) {
  Pos *missing = NULL;

  int loop_size = b->total_size;
  for (int y = 0; y < b->size; y++) {
    for (int x = 0; x < b->size; x++) {
      switch (b->m[board_index(b, x, y)]) {
      case '#':
        loop_size--;
        break;
      case '.':
        buf_push(missing, (Pos){x, y});
        break;
      }
    }
  }

  fill_missing(b, missing, 0, loop_size);
  buf_free(missing);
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

#ifdef PRINT_BOARD
    print_board(&b);
#endif

    uint64_t sum = cost(&b);
    SOL2(9, "pcb cost: %zu\n", sum);
  }

  return 0;
}
