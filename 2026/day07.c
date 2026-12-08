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

typedef struct ast_node {
  bool resolved;
  OP kind;
  Pos pos;
  struct ast_node *children;
} AST_Node;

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

int main() {
  String input = read_input_for_day(07);
  Map *entities = NULL;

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

#ifdef TEST_MODE
    for (ptrdiff_t entity = 0; entity < shlen(entities); entity++) {
      for (Node *value = entities[entity].value; value < buf_end(entities[entity].value); value++) {
        print_node(*value);
      }
    }
#endif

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
   */
  { // part 2
    for (int entity = 0; entity < shlen(entities); entity++) {
      const char *key = entities[entity].key;
      compute_position_of_id(entities, key);
    }

    Node *big_x = shget(entities, "X");
    SOL2(07, "big_x is at %d,%d\n", big_x->pos.x, big_x->pos.y);
  }

  return 0;
}
