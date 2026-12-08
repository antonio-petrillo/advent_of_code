/* #define TEST_MODE */
#include "prelude.c"

typedef struct {
  String seed;
  size_t start;
  int length;
} Input;


int64_t length_after_n_steps(int64_t seed_size, int64_t n) {
    return seed_size + n * (n + 1) / 2;
}

int64_t solve_quadratic(int64_t seed_size, int64_t at) {
    if (at < seed_size) return 0;

    double x = sqrt(0.25 + 2.0 * (double)(at - seed_size + 1)) - 0.5;
    int64_t N = (int64_t)ceil(x);

    return N;
}

char get_char_at_step(String seed, uint64_t at) {
  while (at >= seed.size) {
    int64_t step = solve_quadratic(seed.size, at);
    int64_t prev = length_after_n_steps(seed.size, step - 1);
    int64_t d = at - prev;
    at = 2 * (step - 1) - d;
  }
  return seed.arr[at];
}

int main() {
  String str_input = read_input_for_day(8);
  Input input = {0};

  { // parse input
    Line_Iterator li = init_line_iterator(str_input);
    char _str[128];
    String buf = {
      .is_heap_allocated = false,
      .size = 128,
      .arr = _str,
    };
    next_line(&li, &buf, 128);
    input.seed = (String){
      .is_heap_allocated = true,
      .size = buf.size - 6,
      .arr = strndup(&buf.arr[6], buf.size - 6),
    };
    next_line(&li, &buf, 128);
    String int_str = string_view(buf, 16, buf.size);
    input.start = parse_int_from_string(&int_str);
    next_line(&li, &buf, 128);
    int_str = string_view(buf, 17, buf.size);
    input.length = parse_int_from_string(&int_str);

    printf("Seed: '%.*s'\n", input.seed.size, input.seed.arr);
    printf("Start: '%" PRIi64 "'\n", input.start);
    printf("Length: '%d'\n\n", input.length);
  }

  { // part 1
    // NOTE(nto): brute force
    char *password = NULL;
    for (int i = 0; i < input.seed.size; i++) {
      buf_push(password, input.seed.arr[i]);
    }
    int idx = 0;
    for (int i = 1; buf_len(password) < input.start + input.length; i++) {
      int j = -1;
      for (j = idx + i - 1; j >= idx; j--) {
        buf_push(password, password[j]);
      }
      idx += 1;
    }
    buf_push(password, 0);

    SOL1(8, "password: %.*s\n", input.length, password + input.start - 1);
    buf_free(password);
  }

  { // part 2
    // NOTE(nto): brute force not viable, who would have thought of that!
    char *password = xcalloc(input.length, sizeof(char));
    password[input.length] = 0;
    int64_t offset = 100000000000000 + (int64_t) input.start - 1;

    for (int i = 0; i < input.length; i++) {
      char ch = get_char_at_step(input.seed, offset + i);
      password[i] = ch;
    }

    SOL2(8, "password: %s\n", password);
    free(password);
  }

  return 0;
}
