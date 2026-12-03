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
  /* NOTE(nto):
   * The check on (pos.x < 0 || pos.y < 0) is unnecessary in theory.
   * I need it because I didn't remove the newline from the board,
   * there is an edge case in which the addition of 'NEWLINE_LEN'
   * causes a false positive and give a bad solution down the line.
   *
   * NOTE(nto):
   * I still prefer this so I don't have to pack the input or manage
   * more memory than what I have, at the end is just an exercise.
   */

  if (pos.x < 0 || pos.y < 0) return -1;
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

bool check_points(Array(char) arr, Pos pos, int size, Pos delta) {
  Pos _pos = pos;
  int top_left = pos_to_index(_pos, size);
  _pos.x += delta.x; _pos.y += delta.y;
  int top_right = pos_to_index(_pos, size);
  _pos.x -= delta.y; _pos.y += delta.x;
  int bottom_right = pos_to_index(_pos, size);
  _pos.x -= delta.x; _pos.y -= delta.y;
  int bottom_left = pos_to_index(_pos, size);

  if (top_left >= arr.size
      || top_right < 0 || top_right >= arr.size
      || bottom_right < 0 || bottom_right >= arr.size
      || bottom_left < 0 || bottom_left >= arr.size
     ) {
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

        Pos delta  = (Pos){next_tree.x - pos.x, next_tree.y - pos.y};

        if (check_points(input, pos, board_size, delta)) {
          squares++;
        }
      }
    }
    SOL1(3, "squares: %d\n", squares);
  }

  /* NOTE(nto):
   * Possible optimizatios:
   *
   * Given a position (x, y) on a board the cells to check for squares
   * not aligned can be only on the sub board ([x:], [y:]), I already
   * do this optimization with a lazy trick, see #1.
   * subboard.
   *
   * From a given position (x, y) I can calculate a stopping criteria
   * so I can quit early on the inner loop, this don't change the
   * complexity of the algorithm but in practice can be a noticeable
   * speedup.
   */
  { // part 2
    char ch = 0; Pos pos = {0};
    Board_Iterator bi = init_iterator(input, board_size);
    int squares = 0;
    while (next(&bi, &ch, &pos)) {
      if (ch == '.') {
        continue;
      }
      assert(ch == '#');

      Pos next_tree = {0};
      Board_Iterator sub_iterator = bi;

      while (next(&sub_iterator, &ch, &next_tree)) {
        if (ch == '.') {
          continue;
        }
        assert(ch == '#');
        // #1 Lazy trick
        if (next_tree.x <= pos.x) {
          sub_iterator.pos.x = pos.x + 1;
         continue;
        }

        Pos delta  = (Pos){next_tree.x - pos.x, next_tree.y - pos.y};

        if (check_points(input, pos, board_size, delta)) {
          squares++;
        }
      }
    }
    SOL2(3, "squares: %d\n", squares);
  }

  return 0;
}
