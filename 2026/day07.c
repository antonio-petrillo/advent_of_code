/* #define TEST_MODE */
#include "prelude.c"

typedef enum {
  AT,
  FROM,
  BETWEEN,
} OP;

typedef struct node {
  bool resolved;
  OP kind;
  char *label;
  Pos pos;
  char **others;
} Node;

typedef struct {
  char *key;
  Node *value;
} Map;

void print_node(Node node) {
  printf("parsed: ");
  switch(node.kind) {
  case AT:
    printf("'%s' is at %d,%d\n", node.label, node.pos.x, node.pos.y);
    break;
  case FROM:
    printf("'%s' is %d,%d from '%s'\n", node.label, node.pos.x, node.pos.y, node.others[0]);
    break;
  case BETWEEN:
    printf("'%s' is between (%d) '%s'", node.label, buf_len(node.others), node.others[0]);
    for (char **c = &node.others[1]; c < buf_end(node.others); c++) {
      printf(" and '%s'", *c);
    }
    printf("\n");
    break;
  }
}

Pos compute_position_of_id(Map *entities, const char *label) {
  Map *entry = shgetp_null(entities, label);
  if (!entry) {
    return (Pos){-1, -1};
  }
  for (Node *node = entry->value; node < buf_end(entry->value); node++) {
    switch (node->kind) {
    case AT:
      assert(node->resolved);
      return node->pos;
    case FROM:
      assert(!node->resolved);
      Pos from_pos = compute_position_of_id(entities, node->others[0]);

      if (from_pos.x == -1 && from_pos.y == -1) {
        continue;
      }

      node->pos = sum_pos(node->pos, from_pos);
      node->resolved = true;
      node->kind = AT;
      return node->pos;

    case BETWEEN:
      assert(!node->resolved);

      Pos p1 = compute_position_of_id(entities, node->others[0]);
      Pos p2 = compute_position_of_id(entities, node->others[1]);

      if (p1.x == -1 && p1.y == -1 || p2.x == -1 && p2.y == -1) {
        continue;
      }

      node->pos.x = (p1.x + p2.x) / 2;
      node->pos.y = (p1.y + p2.y) / 2;

      node->resolved = true;
      node->kind = AT;
      return node->pos;
    }
  }

  return (Pos){-1, -1};
}

typedef struct {
  const char *key;
  int value;
} Map_Id;

int assign_id(Map_Id **ids, const char *key) {
  int idx = shgeti(*ids, key);
  if (idx >= 0) {
    return (*ids)[idx].value;
  }
  int id = (int) shlen(*ids);
  shput(*ids, key, id);
  return id;
}

void solve(double *matrix, int m, int n, int target, Pos *result) {
  int w = n + 2;
  int *pivot_col = xcalloc(n, sizeof(int));
  int rank = 0;

  for (int c = 0; c < n && rank < m; c++) {
    int p = rank;
    double mv = fabs(matrix[p * w + c]);
    for (int i = rank + 1; i < m; i++) {
      if (fabs(matrix[i * w + c]) > mv) {
        mv = fabs(matrix[i * w + c]);
        p = i;
      }
    }
    if (mv < 1e-9) continue;

    if (p != rank) {
      for (int j = 0; j < w; j++) {
        double t = matrix[p * w + j];
        matrix[p * w + j] = matrix[rank * w + j];
        matrix[rank * w + j] = t;
      }
    }

    double d = matrix[rank * w + c];
    for (int j = 0; j < w; j++) {
      matrix[rank * w + j] /= d;
    }

    for (int i = 0; i < m; i++) {
      if (i == rank) continue;

      double f = matrix[i * w + c];
      if (f != 0) {
        for (int j = 0; j < w; j++) {
          matrix[i * w + j] -= f * matrix[rank * w + j];
        }
      }
    }
    pivot_col[rank++] = c;
  }

  bool ok = false;
  for (int r = 0; r < rank; r++) {
    if (pivot_col[r] != target) continue;
    ok = true;
    for (int j = 0; j < n; j++) {
      if (j != target && fabs(matrix[r * w + j]) > 1e-9) {
        ok = false;
      }
    }
    result->x = (int) llround(matrix[r * w + n]);
    result->y = (int) llround(matrix[r * w + n + 1]);
  }
  free(pivot_col);
  if (!ok) {
    *result = (Pos){-1, -1};
  }
}

int main() {
  String input = read_input_for_day(07);
  Map *entities = NULL;
  Map_Id *ids = NULL;
  sh_new_arena(ids);
  int m = 0;
  int n = 0;
  int w = 0;
  double *matrix;

  { // parsing input
    char _str[128];
    String str = {
      .is_heap_allocated = false,
      .size = 128,
      .arr = _str,
    };
    Line_Iterator li = init_line_iterator(input);
    int i;
    String integer_str;

    while (next_line(&li, &str, 128)) {
      Node node = {false, AT, NULL, (Pos){0, 0}, NULL};

      int start = 0;
      for (i = 0; i < str.size; i++) {
        if (str.arr[i] == ' ') {
          node.label = strndup(str.arr, i);

          while (str.arr[i] == ' ') { i++; }
          start = i;
          break;
        }
      }

      assert(str.arr[start++] == 'i');
      assert(str.arr[start++] == 's');
      assert(str.arr[start++] == ' ');

      switch (str.arr[start]) {
      // offset from'
      case '+': case '-':
      case '0': case '1': case '2': case '3': case '4':
      case '5': case '6': case '7': case '8': case '9':

        node.kind = FROM;

        for (i = 0; start + i <  str.size; i++) {
          if (str.arr[start + i] == ',') {
            break;
          }
        }

        integer_str = (String){
          .is_heap_allocated = false,
          .size = i,
          .arr = &str.arr[start],
        };

        node.pos.x = parse_int_from_string(&integer_str);

        start += integer_str.size + 1;

        for (i = 0; start + i <  str.size; i++) {
          char ch = str.arr[start + i];
          if (ch == ' ' || ch == '\r' || ch == '\n') {
            break;
          }
        }

        integer_str = (String) {
          .is_heap_allocated = false,
          .size = i,
          .arr = &str.arr[start],
        };
        node.pos.y = parse_int_from_string(&integer_str);

        start += integer_str.size;

        if (str.arr[start++] == ' ') {
          assert(str.arr[start++] == 'f');
          assert(str.arr[start++] == 'r');
          assert(str.arr[start++] == 'o');
          assert(str.arr[start++] == 'm');
          assert(str.arr[start++] == ' ');


          for (i = 0; start + i < str.size; i++) {
            if (str.arr[start + i] == '\r' || str.arr[start + i] == '\n') {
              break;
            }
          }

          char *from_label = strndup(&str.arr[start], i);
          buf_push(node.others, from_label);
        }

        break;

      case 'a': //  'at'
        node.kind = AT;
        node.resolved = true;
        assert(str.arr[start++] == 'a');
        assert(str.arr[start++] == 't');
        assert(str.arr[start++] == ' ');

        for (i = 0; start + i <  str.size; i++) {
          if (str.arr[start + i] == ',') {
            break;
          }
        }

        integer_str = (String){
          .is_heap_allocated = false,
          .size = i,
          .arr = &str.arr[start],
        };

        node.pos.x = parse_int_from_string(&integer_str);

        start += integer_str.size + 1;

        for (i = 0; start + i <  str.size; i++) {
          char ch = str.arr[start + i];
          if (ch == ' ' || ch == '\r' || ch == '\n') {
            break;
          }
        }

        integer_str = (String) {
          .is_heap_allocated = false,
          .size = i,
          .arr = &str.arr[start],
        };
        node.pos.y = parse_int_from_string(&integer_str);
        break;

      case 'b': // 'between'
        node.kind = BETWEEN;
        assert(str.arr[start++] == 'b');
        assert(str.arr[start++] == 'e');
        assert(str.arr[start++] == 't');
        assert(str.arr[start++] == 'w');
        assert(str.arr[start++] == 'e');
        assert(str.arr[start++] == 'e');
        assert(str.arr[start++] == 'n');
        assert(str.arr[start++] == ' ');

        for (i = 0; start + i < str.size; i++) {
          if (str.arr[start + i] == '\r' || str.arr[start + i] == '\n') {
            break;
          }

          if (str.arr[start + i] == ' '){
            char *other = strndup(&str.arr[start], i);
            buf_push(node.others, other);

            start += ++i;
            // skip and
            if (str.arr[start] == 'a') {
              start += 4;
            }
            i = -1;
          }
        }

        char *other = strndup(&str.arr[start], i);
        buf_push(node.others, other);
        break;
      }

      int sh_idx = shgeti(entities, node.label);
      if (sh_idx < 0) {
        shput(entities, node.label, NULL);
      }
      Map *entry = shgetp(entities, node.label);
      buf_push(entry->value, node);
    }

    for (ptrdiff_t entity = 0; entity < shlen(entities); entity++) {
      for (Node *value = entities[entity].value; value < buf_end(entities[entity].value); value++) {
#ifdef TEST_MODE
        print_node(*value);
#endif
        assign_id(&ids, value->label);
        switch (value->kind) {
        case FROM:
          assign_id(&ids, value->others[0]);
          break;
        case BETWEEN:
          assign_id(&ids, value->others[0]);
          assign_id(&ids, value->others[1]);
          break;
        }
        m++;
      }
    }

    n = (int) shlen(ids);
    w = n + 2;
    matrix = xcalloc(m * w, sizeof(double));

    int row = 0;
    for (ptrdiff_t entity = 0; entity < shlen(entities); entity++) {
      for (Node *node = entities[entity].value; node < buf_end(entities[entity].value); node++) {
        double *r = &matrix[row * w];
        int c = assign_id(&ids, node->label);

        switch (node->kind) {
        case AT:
          r[c]     += 1;
          r[n]     = node->pos.x;
          r[n + 1] = node->pos.y;
          break;
        case FROM:
          r[c]     += 1;
          r[assign_id(&ids, node->others[0])] -= 1;
          r[n]     = node->pos.x;
          r[n + 1] = node->pos.y;
          break;
        case BETWEEN:
          r[c] += 2;
          r[assign_id(&ids, node->others[0])] -= 1;
          r[assign_id(&ids, node->others[1])] -= 1;
          break;
        }
        row++;
      }
    }
  }

  { // part 1
    Pos shovel = compute_position_of_id(entities, "SHOVEL");

    SOL1(07, "SHOVEL is at %d,%d\n", shovel.x, shovel.y);
  }

  /* NOTE(nto)
   * Running "awk '{print $1}' day07.txt | sort -u | wc -l" I noticed that many instructions
   * have duplicates, the input is constructed in such way that I can resolve the part 1
   * using only the last duplicate per entry, now for part 2 this is not enough.
   *
   * I should change my logic to consider all the duplicates for a node.
   *
   * Again I can't figure out how to solve part 2, taking a look at aoc reddit I saw how many
   * people approached the proble writing a gaussian elimination.
   *
   * By myself I've already found the equations for the instructions.
   * My approach was to compute the id until all are resolved.
   * If I had explore an unknown node in which the neighbours are already resolved
   * I can deduce the position of that node.
   *
   * Let A and B be known position and C the unknown, OFF the offset for a FROM instr.
   * |  Instr  |   Formulae  |
   * |---------|-------------|
   * |      AT | C = A       |
   * |    FROM | C = A + OFF |
   * | BETWEEN | C = 2A - B  |
   * |---------|-------------|
   *
   * With these I can build a system of equation and solve for 'X'.
   */
  { // part 2
    int x_idx = shgeti(ids, "X");
    assert(x_idx >= 0);

    Pos result = {-1, -1};
    solve(matrix, m, n, ids[x_idx].value, &result);
    assert(result.x != -1 && result.y != -1);

    SOL2(7, "X is at %d,%d\n", result.x, result.y);
  }

  return 0;
}
