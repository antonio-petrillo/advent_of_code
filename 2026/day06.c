/* #define TEST_MODE */
#include "prelude.c"

typedef struct {
  int id;
  int *adjacents;
} Entry;

typedef struct {
  int size;
  Bit_Vector m;
} Graph;

int pos_to_index(Pos pos, int row_size) {
  int index = pos.y * row_size + pos.x;
  assert(index < row_size);
  return index;
}

int main() {
  String input = read_input_for_day(06);
  Graph graph = (Graph){-1, (Bit_Vector){0}};

  { // input parsing

    Entry *_graph = NULL;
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
      buf_push(_graph, _entry);
      Entry *entry = &_graph[buf_len(_graph) - 1];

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

    graph.size++; // indexes start from 1
    graph.m = make_bit_vector(graph.size * graph.size);
    for (Entry *e = _graph; e < buf_end(_graph); e++) {

      for (int *iter = e->adjacents; iter < buf_end(e->adjacents); iter++) {
        int idx = e->id * graph.size + *iter;
        set_bit(&graph.m, idx);
        idx = *iter * graph.size + e->id;
        set_bit(&graph.m, idx);
      }

      buf_free(e->adjacents);
    }
    buf_free(_graph);
  }

  { // part 1
    int id = -1;

    int *queue = NULL;
    Bit_Vector seen = make_bit_vector(graph.size);

    for (int i = 0; i < graph.size; i++) {
      int adj_count = 0;
      for (int j = 0; j < graph.size; j++) {
        int idx = i * graph.size + j;
        if (test_bit(&graph.m, idx)) {
          adj_count++;
        }
      }

      if (adj_count == 2) {
        queue_enqueue(queue, i);
        set_bit(&seen, i);
      }
    }

    while (queue_len(queue) > 1) {
      int start = queue_dequeue(queue);

      for (int i = 0; i < graph.size; i++) {
        int idx = start * graph.size + i;
        /* NOTE(nto):
         * First I check that this is an edge in the graph
         * and then I check that the destination vertex has not yet been seen
         */
        if (test_bit(&graph.m, idx) && !test_bit(&seen, i)) {
          set_bit(&seen, i);
          queue_enqueue(queue, i);
        }
      }
    }

    delete_bit_vector(&seen);

    SOL1(06, "center id: %d\n", queue_dequeue(queue));
    queue_free(queue);
  }

  return 0;
}
