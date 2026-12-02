#define TEST_MODE
#include "prelude.c"

typedef enum {
  RED,
  ORANGE,
  YELLOW,
  GREEN,
  BLUE,
  VIOLET,
  WAYPOINT_COUNT,
} Waypoint;


Waypoint char_to_waypoint(char ch) {
  Waypoint waypoint = RED;
  switch (ch) {
  case 'r':
    waypoint = RED;
    break;
  case 'o':
    waypoint = ORANGE;
    break;
  case 'y':
    waypoint = YELLOW;
    break;
  case 'g':
    waypoint = GREEN;
    break;
  case 'b':
    waypoint = BLUE;
    break;
  case 'v':
    waypoint = VIOLET;
    break;

  default:
    assert(0 && "unexpected token");
  }
  return waypoint;
}

const char *waypoint_to_str(Waypoint wp) {
#define CASE(c) case c: return #c
  switch (wp) {
    CASE(RED);
    CASE(ORANGE);
    CASE(YELLOW);
    CASE(GREEN);
    CASE(BLUE);
    CASE(VIOLET);
  default:
    assert(0 && "unknown waypoint");
  }
  return NULL;
}

Waypoint next_pos(int counts[WAYPOINT_COUNT], Waypoint pos) {
  Waypoint next = (pos - 1) % WAYPOINT_COUNT;
  int x = 0;
  while (counts[next] < 0) {
    next = (pos - 1) % WAYPOINT_COUNT;
    x++;
    if ( x == WAYPOINT_COUNT) break;
  }
  return next;
}

int main() {
  Array(char) input = read_input_for_day(2);

  { // part 1
    Waypoint pos = RED;
    int distance = 0;

    for (int i = 0; i < input.size; i++) {
      char ch = input.arr[i];
      if (ch == '\r' || ch == '\n') continue;

      Waypoint waypoint = char_to_waypoint(ch);

      if (waypoint > pos) {
        distance += (int)(waypoint - pos);
      } else {
        distance += (int)(waypoint + 1 + VIOLET - pos);
      }

      pos = waypoint;
    }

    SOL1(2, "distance traveled = %d\n", distance);
  }

  { // part 2
    int counts[WAYPOINT_COUNT];
    memset(counts, 0, sizeof(counts));

    Waypoint pos = char_to_waypoint(input.arr[0]);

    for (int i = 0; i < input.size; i++) {
      char ch = input.arr[i];
      if (ch == '\r' || ch == '\n') continue;
      Waypoint waypoint = char_to_waypoint(ch);

      counts[waypoint]++;
    }

    int distance = 0;

    SOL2(2, "distance traveled = %d\n", distance);
  }

  return 0;
}
