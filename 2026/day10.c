/* #define TEST_MODE */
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

    // NOTE(nto): consume the line ending (\n or \r\n)
    if (i < input.size && input.arr[i] == '\r') i++;
    if (i < input.size && input.arr[i] == '\n') i++;

    if (len == 0) { // NOTE(nto): blank line: board finished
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
  if (cur.rows > 0) buf_push(boards, cur); // NOTE(nto): last board has no blank line after it
  return boards;
}

int board_index(Board *b, Pos pos) {
  return pos.y * b->cols + pos.x;
}

typedef struct {
  Pos key;
  uint64_t value; // distance
} Entry;

static const Pos deltas[4] = {
  {-1, 0},
  {0, -1},
  {1, 0},
  {0, 1},
};

uint64_t bfs(Board *b, Pos start) {
  uint64_t distance = 0;

  Pos *queue = NULL;
  queue_push(queue, start);
  Entry *seen = NULL;
  hmput(seen, start, 0);

  while (!queue_is_empty(queue)) {
    Pos node = queue_pop(queue);
    uint64_t dist = hmget(seen, node);

    for (int i = 0; i < 4; i++) {
      Pos neighbour = sum_pos(node, deltas[i]);
      if (hmgeti(seen, neighbour) < 0 && b->m[board_index(b, neighbour)] != '#') {
        hmput(seen, neighbour, dist + 1);
        queue_push(queue, neighbour);
        if (b->m[board_index(b, neighbour)] == 'S') {
          distance = dist + 1;
          goto found;
        }
      }
    }
  }
 found:
  hmfree(seen);
  queue_free(queue);

  return distance;
}

uint64_t cost(Board *b) {
  uint64_t cost_per_board = 0;
  Pos *robots = NULL;
  for (int i = 0; i < b->cols; i++) {
    for (int j = 0; j < b->rows; j++) {
      Pos robot = {i, j};
      if (b->m[board_index(b, robot)] == '@') {
        buf_push(robots, robot);
      }
    }
  }

  for (Pos *robot = robots; robot < buf_end(robots); robot++) {
    cost_per_board += bfs(b, *robot);
  }

  buf_free(robots);

  return cost_per_board;
}

int main() {
  String input = read_input_for_day(10);

  Board *boards = NULL;
  boards = parse_boards(input);

  { // part 1
    uint64_t ans = 1;
    for (Board *iter = boards; iter < buf_end(boards); iter++) {
      ans *= cost(iter);
    }

    SOL1(10, "ans := %" PRIu64, ans);
  }

  { // part 2

  }

  return 0;
}
