/* #define TEST_MODE */
#include "prelude.c"

typedef enum {
  RED,
  ORANGE,
  YELLOW,
  GREEN,
  BLUE,
  VIOLET,
  COLORS_COUNT,
  UNKNOWN,
} Color;

Color char_to_color(char ch) {
  switch (ch) {
  case 'r': return RED;
  case 'o': return ORANGE;
  case 'y': return YELLOW;
  case 'g': return GREEN;
  case 'b': return BLUE;
  case 'v': return VIOLET;
  default:  return UNKNOWN;
  }
}

int main() {
  Array(char) input = read_input_for_day(4);

  { // part 1
    const int BACKING_SIZE = 128;
    char backing[BACKING_SIZE];
    memset(backing, 0, sizeof(backing));
    String buf = {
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
    while (next_line(&li, &buf, BACKING_SIZE)) {
      bool all_wildcard = true;
      for (int i = 0; i < buf.size; i++) {
        if (buf.arr[i] != '?') {
          all_wildcard = false;
          break;
        }
      }
      if (all_wildcard) {
        cost += 1;
        continue;
      }

      for (int i = 1; i <= buf.size; i++) {
        substr.size = i;
        memcpy(substr.arr, buf.arr, substr.size);
        substr.arr[i] = 0;

        bool ok = true;
        for (int j = 0; j < buf.size; j++) {
          char ch = buf.arr[j];
          char test_ch = substr.arr[j % substr.size];

          if (ch == '?') continue;
          else if (ch != '?' && test_ch == '?') {
            test_ch = ch;
            substr.arr[j % substr.size] = ch;
          }
          if (ch != test_ch) {
            ok = false;
            break;
          }
        }
        if (ok) {
          cost += substr.size;
          break;
        }
      }
    }

    SOL1(4, "cost: %d\n", cost);
  }

  return 0;
}
