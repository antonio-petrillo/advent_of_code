/* #define TEST_MODE */
#include "prelude.c"

typedef struct {
  int id;
  int *adjacents;
} Entry;

typedef struct {
  int size;
  Entry *entries;
} Graph;

int entry_cmp(const void *e1, const void *e2) {
  const Entry *_e1 = (const Entry *) e1;
  const Entry *_e2 = (const Entry *) e2;
  return _e1->id - _e2->id;
}

typedef enum {
  X_FIRST,
  Y_FIRST,
  STRATEGY_COUNT,
} Strategy;

Pos strategies_moves[STRATEGY_COUNT][4] = {
  {{1, 0}, {0, 1}, {-1, 0}, {0, -1}},
  {{0, 1}, {1, 0}, {0, -1}, {-1, 0}}
};

int main() {
  String input = read_input_for_day(06);
  Graph graph = (Graph){-1, NULL};

  { // input parsing

    /* NOTE(nto):
     * My old implementation was quite wasteful, the input is a very sparse graph,
     * each entry has at most 4 adjacents.
     *
     * Before continuing I prefer to fix this right now.
     */
    char backing[128];
    String str = {
      .is_heap_allocated = false,
      .size = 128,
      .arr = backing,
    };
    Line_Iterator li = init_line_iterator(input);

    while (next_line(&li, &str, 128)) {
      int i = 0;
      Entry _entry = (Entry){-1, NULL};
      buf_push(graph.entries, _entry);
      Entry *entry = &graph.entries[buf_len(graph.entries) - 1];

      for (; i < str.size; i++) {
        if (str.arr[i] == '-') {
          String substr = string_view(str, 0, i);
          entry->id = parse_int_from_string(&substr);
          graph.size = MAX(graph.size, entry->id);
          break;
        }
      }
      ++i; // skip hyphen

      int start = i;
      while (i < str.size) {
        for (; i < str.size; i++) {
          char ch = str.arr[i];
          if (ch == '\n' || ch == '\r' || ch == ',') {
            break;
          }
        }

        String substr = string_view(str, start, i);
        int adjacent = parse_int_from_string(&substr);
        buf_push(entry->adjacents, adjacent);
        start = i + 1;
        i++;
      }
    }

    graph.size++;

    Entry *entries = xcalloc(graph.size, sizeof(Entry));
    for (int i = 0; i < graph.size; i++) {
      entries[i].id = i;
    }

    for (Entry *e = graph.entries; e < buf_end(graph.entries); e++) {
      for (int *adj = e->adjacents; adj < buf_end(e->adjacents); adj++) {
        buf_push(entries[e->id].adjacents, *adj);
        buf_push(entries[*adj].adjacents, e->id);
      }
    }

    // NOTE(nto): now graph.entries is no more a stretchy buffer
    buf_free(graph.entries);
    graph.entries = entries;
  }

  { // part 1
    Entry *queue = NULL;
    Bit_Vector seen = make_bit_vector(graph.size);

    for (int i = 0; i < graph.size; i++) {
      Entry *e = &graph.entries[i];
      int adj_count = buf_len(e->adjacents);

      if (adj_count == 2) {
        queue_push(queue, *e);
        set_bit(&seen, e->id);
      }
    }

    while (queue_len(queue) > 1) {
      Entry from = queue_pop(queue);

      for (int *adj = from.adjacents; adj < buf_end(from.adjacents); adj++) {
        if (!test_bit(&seen, *adj)) {
          set_bit(&seen, *adj);
          queue_push(queue, graph.entries[*adj]);
        }
      }
    }

    delete_bit_vector(&seen);

    SOL1(06, "center id: %d\n", queue_pop(queue).id);
    queue_free(queue);
  }

#if defined(TEST_MODE)
  printf("In test mode part 2 cannot be executed\n");
  exit(0);
#endif

  { // part 2

    Pos *grid = xcalloc(graph.size, sizeof(Pos));
    Entry *queue = NULL;

    typedef struct control_point {
      int id;
      Pos pos;
    } Control_Point;
    Control_Point control_points[3] = {{1, (Pos){47, 30}}, {2, (Pos){29, 59}}, {3, (Pos){56, 35}}};

    int corners[4] = {0, 0, 0, 0};

    for (int i = 0; i < 3; i++) {
      Control_Point cp = control_points[i];
      printf("id: %d {", cp.id);
      for (int *adj = graph.entries[cp.id].adjacents; adj < buf_end(graph.entries[cp.id].adjacents); adj++) {
        printf("%d, ", *adj);
      }
      puts("}");
    }

    Pos *plane = xcalloc(graph.size, sizeof(Pos));
    for (int i = 0; i < 3; i++) {
      Control_Point control = control_points[i];
      for (Strategy strat = X_FIRST; strat < STRATEGY_COUNT; strat++) {
        Pos *strat_moves = strategies_moves[strat];
        int strat_idx = 0;

        plane[control.id] = control.pos;

        queue_clear(queue);
        Bit_Vector seen = make_bit_vector(graph.size);
        queue_push(queue, graph.entries[control.id]);

        while (!queue_is_empty(queue)) {
          Entry from = queue_pop(queue);

          for (int *to = from.adjacents; to < buf_end(from.adjacents); to++) {
            if (!test_bit(&seen, *to)) {
              set_bit(&seen, *to);
              queue_push(queue, graph.entries[*to]);
              plane[*to] = sum_pos(plane[from.id], strat_moves[strat_idx]);
              strat_idx = (strat_idx + 1) & 3;
            }
          }
        }

        delete_bit_vector(&seen);

        for (int i = 0; i < 3; i++) {
          struct control_point point = control_points[i];
          Pos pos = plane[2026];
          if (pos.x == point.pos.x && pos.y == point.pos.y) {
            printf("2026 position: %d,%d\n", pos.x, pos.y);
          }
        }
      }
    }
  }

  return 0;
}
