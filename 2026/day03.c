/* #define TEST_MODE */
#include "prelude.c"

typedef struct { int x, y; } Pos;

typedef struct {
  Array(char) b;
  int size;
  Pos pos;
  bool exhausted;
} Board_Iterator;

Board_Iterator init_iterator(Array(char) b, int size) {
  Board_Iterator bi = {
    .b = b,
    .size = size,
    .pos = (Pos){0, 0},
    .exhausted = false,
  };
  return bi;
}

int pos_to_index(Pos pos, int size) {
  return pos.y * (size + NEWLINE_LEN) + pos.x;
}

bool next(Board_Iterator *bi, char *ch, Pos *pos) {
  assert(!bi->exhausted);

 again:
  int index = pos_to_index(bi->pos, bi->size);
  if (index >= bi->b.size) {
    bi->exhausted = true;
    return false;
  }

  char _ch = bi->b.arr[index];
  if (_ch == '\r' || _ch == '\n') {
    bi->pos.y++;
    bi->pos.x = 0;
    goto again;
  }

  *ch = _ch;

  *pos = bi->pos;
  bi->pos.x++;

  return true;
}

bool next_until_newline(Board_Iterator *bi, char *ch, Pos *pos) {
  assert(!bi->exhausted);

  int index = pos_to_index(bi->pos, bi->size);
  if (index >= bi->b.size) {
    bi->exhausted = true;
    return false;
  }

  char _ch = bi->b.arr[index];
  if (_ch == '\r' || _ch == '\n') {
    bi->pos.y++;
    bi->pos.x = 0;
    return false;
  }

  *ch = _ch;

  *pos = bi->pos;
  bi->pos.x++;

  return true;
}

bool check_points(Array(char) arr, Pos pos, int size, int side) {
  int top_left = pos_to_index(pos, size);
  Pos _pos = pos;
  _pos.x += side;
  int top_right = pos_to_index(_pos, size);
  _pos.y += side;
  int bottom_right = pos_to_index(_pos, size);
  _pos.x -= side;
  int bottom_left = pos_to_index(_pos, size);

  if (top_left >= arr.size
      || top_right >= arr.size
      || bottom_left >= arr.size
      || bottom_right >= arr.size) {
    return false;
  }

  return arr.arr[top_left] == '#'
    && arr.arr[top_left] == arr.arr[top_right]
    && arr.arr[top_left] == arr.arr[bottom_left]
    && arr.arr[top_left] == arr.arr[bottom_right];
}

int main() {
  Array(char) input = read_input_for_day(3);
  int board_size = 0;
  for (int i = 0; input.arr[i] != '\r' && input.arr[i] != '\n'; i++) {
    board_size++;
  }

  printf("board_size: %d\n", board_size);

  { // part 1
    char ch = 0; Pos pos = {0};
    Board_Iterator bi = init_iterator(input, board_size);
    int squares = 0;
    while (next(&bi, &ch, &pos)) {
      if (ch == '.') {
        continue;
      }
      assert(ch == '#');

      Pos next_tree = {0};

      Board_Iterator row_iterator = bi;
      while (next_until_newline(&row_iterator, &ch, &next_tree)) {
        if (ch == '.') {
          continue;
        }
        assert(ch == '#');

        int side = next_tree.x - pos.x;

        if (check_points(input, pos, board_size, side)) {
          squares++;
        }
      }
    }
    SOL1(3, "squares: %d\n", squares);
  }

  { // part 2
  }
  
  return 0;
}
