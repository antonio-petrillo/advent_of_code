#define TEST_MODE
#include "prelude.c"

typedef struct {
  int rows, cols;
  char *m;
} Board;

void print_board(Board *b) {
  printf("Board(%d, %d):\n", b->rows, b->cols);
  for (int i = 0; i < b->rows; i++) {
    printf("%.*s\n", b->cols, &b->m[i * b->cols]);
  }
  printf("\n");
}

Board *parse_boards(String input) {
  Board *boards = NULL;
  Board cur = {};
  int i = 0;

  while (i < input.size && input.arr[i] != '\0') {
    int start = i;
    while (i < input.size && input.arr[i] != '\n' && input.arr[i] != '\r' && input.arr[i] != '\0')
      i++;
    int len = i - start;

    // consume the line ending (\n or \r\n)
    if (i < input.size && input.arr[i] == '\r') i++;
    if (i < input.size && input.arr[i] == '\n') i++;

    if (len == 0) {               // blank line: board finished
      if (cur.rows > 0) {
        buf_push(boards, cur);
        cur = (Board){0};
      }
      continue;
    }

    if (cur.rows == 0) cur.cols = len;
    assert(len == cur.cols);

    for (int j = 0; j < len; j++) buf_push(cur.m, input.arr[start + j]);
    cur.rows++;
  }
  if (cur.rows > 0) buf_push(boards, cur);   // last board has no blank line after it
  return boards;
}

int main() {
  String input = read_input_for_day(10);

  Board *boards = NULL;

  { // parse input
    boards = parse_boards(input);

    for (Board *iter = boards; iter < buf_end(boards); iter++) {
      print_board(iter);
    }
  }

  return 0;
}
