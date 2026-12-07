#define TEST_MODE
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

  return 0;
}
