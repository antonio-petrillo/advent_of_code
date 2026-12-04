/* #define TEST_MODE */
#include "prelude.c"

int compute_cost(String *substr, String *target) {
  bool all_wildcard = true;
  for (int i = 0; i < target->size; i++) {
    if (target->arr[i] != '?') {
      all_wildcard = false;
      break;
    }
  }
  if (all_wildcard) {
    return 1;
  }

  for (int i = 1; i <= target->size; i++) {
    substr->size = i;
    memcpy(substr->arr, target->arr, substr->size);
    substr->arr[i] = 0;

    bool ok = true;
    for (int j = 0; j < target->size; j++) {
      char ch = target->arr[j];
      char test_ch = substr->arr[j % substr->size];

      if (ch == '?') continue;
      else if (ch != '?' && test_ch == '?') {
        // NOTE(nto): 'istantiate' the wildcard
        test_ch = ch;
        substr->arr[j % substr->size] = ch;
      }
      if (ch != test_ch) {
        ok = false;
        break;
      }
    }
    if (ok) {
      return substr->size;
      break;
    }
  }

  exit(1);
  return -1;
}

int main() {
  Array(char) input = read_input_for_day(4);

  { // part 1
    const int BACKING_SIZE = 128;
    char backing[BACKING_SIZE];
    memset(backing, 0, sizeof(backing));
    String line = {
      .size = BACKING_SIZE,
      .is_heap_allocated = false,
      .arr = backing,
    };

    char backing2[BACKING_SIZE];
    memset(backing, 0, sizeof(backing));
    String substr = {
      .size = BACKING_SIZE,
      .is_heap_allocated = false,
      .arr = backing2,
    };

    int cost = 0;
    Line_Iterator li = init_line_iterator(input);
    while (next_line(&li, &line, BACKING_SIZE)) {
      cost += compute_cost(&substr, &line);
    }

    SOL1(04, "cost: %d\n", cost);
  }

  { // part 2
    char *backing = calloc(input.size, sizeof(char));
    assert(backing);
    int idx = 0;
    // NOTE(nto): pack input into a single barcode
    for (int i = 0; i < input.size; i++) {
      char ch = input.arr[i];
      if (ch != '\r' && ch != '\n') {
        backing[idx++] = ch;
      }
    }

    backing[idx] = 0;

    String packed_input = {
      .is_heap_allocated = true,
      .size = idx,
      .arr = backing,
    };

    backing = calloc(idx, sizeof(char));
    assert(backing);
    memcpy(backing, packed_input.arr, idx);

    String substr = {
      .is_heap_allocated = true,
      .size = idx,
      .arr = backing,
    };

    int cost = compute_cost(&substr, &packed_input);
    SOL2(04, "cost: %d\n", cost);
  }

  return 0;
}
