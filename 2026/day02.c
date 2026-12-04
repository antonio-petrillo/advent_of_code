/* #define TEST_MODE */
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

int waypoint_distance(Waypoint w1, Waypoint w2) {
  int dist = (int)(w2 - w1);
  if (w2 <= w1) {
    dist += (int)WAYPOINT_COUNT;
  }
  return dist;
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


      distance += waypoint_distance(pos, waypoint);

      pos = waypoint;
    }

    SOL1(02, "distance traveled = %d\n", distance);
  }

  { // part 2
    int counts[WAYPOINT_COUNT];
    memset(counts, 0, sizeof(counts));


    for (int i = 0; i < input.size; i++) {
      char ch = input.arr[i];
      if (ch == '\r' || ch == '\n') continue;
      Waypoint waypoint = char_to_waypoint(ch);

      counts[waypoint]++;
    }

    /* NOTE(nto):
     * The robot always start at waypoint RED, hence if there is one RED
     * instruction it jump +6, it is in an edge case from the algorithm below.
     *
     * Although I could have used WAYPOINT_COUNT directly since in the puzzle
     * input there is at least a 'r', but with this I pass all the provided
     * examples.
     */
    int distance = counts[RED] > 0 ? WAYPOINT_COUNT : 0;
    Waypoint pos = RED;
    while (true) {
      distance += (counts[pos] - 1) * WAYPOINT_COUNT;

      Waypoint next = pos;
      do {
        next = mod(next - 1, WAYPOINT_COUNT);
      } while (counts[next] <= 0);

      if (next == RED) break;

      distance += waypoint_distance(pos, next);
      pos = next;
    }

    SOL2(02, "distance traveled = %d\n", distance);
  }

  return 0;
}
