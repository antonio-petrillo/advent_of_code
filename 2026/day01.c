/* #define TEST_MODE */

#include "prelude.c"

int parse_num(Array(char) arr, int index, int *n) {
  *n = 0;
  int i;
  for (i = index; i < arr.size; i++) {
    char ch = arr.arr[i];
    if (ch < '0' || ch > '9') break;
    (*n) = (*n) * 10 + (ch - '0');
  }
  return i;
}

int skip_newline(Array(char) arr, int index) {
  if (index >= arr.size) return index;

  switch (arr.arr[index]) {
  case '\r':
    index++;
    assert(index < arr.size);
  case '\n':
    index++;
    break;
  }

  return index;
}

int main() {
  Array(char) input = read_input_for_day(1);

  int counts[1000];
  memset(counts, -1, sizeof(counts));

  {
    int i = 0;
    while (true) {
      int n = 0;
      i = parse_num(input, i, &n);
      if (i >= input.size) break;
      counts[n]++;
      i = skip_newline(input, i);
      if (i >= input.size) break;
    }
  }

  { // part 1
    int most_common[3] = {0, 0, 0};
    int most_common_idx[3] = {0, 0, 0};
    for (int i = 0; i < 1000; i++) {
      int n = counts[i];
      if (n >= most_common[0]) {
        most_common[2] = most_common[1];
        most_common[1] = most_common[0];
        most_common[0] = n;

        most_common_idx[2] = most_common_idx[1];
        most_common_idx[1] = most_common_idx[0];
        most_common_idx[0] = i;
      } else if (n >= most_common[1]) {
        most_common[2] = most_common[1];
        most_common[1] = n;

        most_common_idx[2] = most_common_idx[1];
        most_common_idx[1] = i;

      } else if (n >= most_common[2]) {
        most_common[2] = n;
        most_common_idx[2] = i;
      }
    }

    SOL1(01,"%d\n", most_common_idx[0] * most_common_idx[1] * most_common_idx[2]);
  }

  { // part 2
    int least_common[3] = {1000, 1000, 1000};
    int least_common_idx[3] = {-1, -1, -1};
    for (int i = 0; i < 1000; i++) {
      int n = counts[i];
      if (n < 0) continue;
      if (n <= least_common[0]) {
        least_common[2] = least_common[1];
        least_common[1] = least_common[0];
        least_common[0] = n;

        least_common_idx[2] = least_common_idx[1];
        least_common_idx[1] = least_common_idx[0];
        least_common_idx[0] = i;

      } else if (n <= least_common[1]) {
        least_common[2] = least_common[1];
        least_common[1] = n;

        least_common_idx[2] = least_common_idx[1];
        least_common_idx[1] = i;

      } else if (n <= least_common[2]) {
        least_common[2] = n;

        least_common_idx[2] = i;
      }
    }

    SOL2(01,"%d\n", least_common_idx[0] * least_common_idx[1] * least_common_idx[2]);
  }
  return 0;
}
