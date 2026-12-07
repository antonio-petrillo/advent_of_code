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

void bfs(Graph *g, int src, int *distances) {
  assert(distances != NULL);
  memset(distances, -1, sizeof(int) * g->size);
  distances[src] = 0;
  int *queue = NULL;
  queue_push(queue, src);

  while (!queue_is_empty(queue)) {
    int from = queue_pop(queue);
    for (int *to = g->entries[from].adjacents;
         to < buf_end(g->entries[from].adjacents);
         to++) {
      if (distances[*to] < 0) {
        distances[*to]  = distances[from] + 1;
        queue_push(queue, *to);
      }
    }
  }

  queue_free(queue);
}

Pos orient(Pos pos, int transform) {
  if (transform & 4) {
    pos.x = -pos.x;
  }
  for (int i = 0; i < (transform & 3); i++) {
    pos = (Pos){.x = -pos.y, .y = pos.x};
  }
  return pos;
}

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

  { // part 2
    int corner = -1;
    for (int i = 0; i < graph.size; i++) {
      Entry *e = &graph.entries[i];
      int adj_count = buf_len(e->adjacents);

      if (adj_count == 2) {
        corner = i;
        break;
      }
    }

    int *distances_from_corner = xcalloc(graph.size, sizeof(int));
    bfs(&graph, corner, distances_from_corner);

    int other_corner = -1;
    int grid_size = INT_MAX;

    for (int i = 0; i < graph.size; i++) {
      if (i == corner) continue;
      if (buf_len(graph.entries[i].adjacents) == 2 && distances_from_corner[i] < grid_size) {
        grid_size = distances_from_corner[i];
        other_corner = i;
        break;
      }
    }
    int *distances_from_other_corner = xcalloc(graph.size, sizeof(int));
    bfs(&graph, other_corner, distances_from_other_corner);

    Pos *absolute = xcalloc(graph.size, sizeof(Pos));
    for (int i = 0; i < graph.size; i++) {
      if (distances_from_corner[i] < 0) continue;

      int v = (distances_from_corner[i] + distances_from_other_corner[i] - grid_size) / 2;
      absolute[i] = (Pos){distances_from_corner[i] - v, v};
    }

#if defined(TEST_MODE)
    Pos control_points[4] = {{0, 0}, {11, 20}, {10, 22}, {12, 20}};
    int target = 7;
#else
    Pos control_points[4] = {{0, 0}, {47, 30}, {29, 59}, {56, 35}};
    int target = 2026;
#endif

    for (int transform = 0; transform < 8; transform++) {
      Pos ligth_1 = orient(absolute[1], transform);
      Pos offset = {control_points[1].x - ligth_1.x, control_points[1].y - ligth_1.y};
      Pos ligth_2 = sum_pos(orient(absolute[2], transform), offset);
      Pos ligth_3 = sum_pos(orient(absolute[3], transform), offset);

      if (ligth_2.x == control_points[2].x && ligth_2.y == control_points[2].y &&
          ligth_3.x == control_points[3].x && ligth_3.y == control_points[3].y) {
        Pos r = sum_pos(orient(absolute[target], transform), offset);

        SOL2(06, "%d is at %d,%d\n", target, r.x, r.y);
        break;
      }

    }

  }

  return 0;
}
