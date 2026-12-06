/* #define TEST_MODE */
#include "prelude.c"

typedef enum {
  NUM,
  MUL,
  DIV,
  ARROW,
  OCT,
  BKSP,
  TOKEN_KIND_COUNT,
} Token_Kind;

typedef struct {
  Token_Kind kind;
  int nums[2];
} Token;

DefArray(Token);

void print_token(Token *tok) {
  switch (tok->kind) {
  case NUM:
    printf("Tok(Num)   => [%d]\n", tok->nums[0]);
    break;
  case MUL:
    printf("Tok(Mul)   => [*%d]\n", tok->nums[0]);
    break;
  case DIV:
    printf("Tok(Div)   => [/%d]\n", tok->nums[0]);
    break;
  case ARROW:
    printf("Tok(Arrow) => [%d->%d]\n", tok->nums[0], tok->nums[1]);
    break;
  case OCT:
    printf("Tok(OCT)   => [oct]\n");
    break;
  case BKSP:
    printf("Tok(BKSP)  => [bksp]\n");
    break;
  }
}

void print_tokens(Array(Token) *arr) {
  for (int i = 0; i < arr->size; i++) {
    printf("[%d] => ", i);
    print_token(&arr->arr[i]);
  }
  printf("\n");
}

typedef int Display;

void run_instr(Display *display, Token *tok) {
  switch (tok->kind) {
  case NUM:
    *display = *display * 10 + tok->nums[0];
    break;

  case MUL:
    *display *= tok->nums[0];
    break;

  case DIV:
    *display /= tok->nums[0];
    break;

  case ARROW: {
    int res = 0, pow = 1;
    do {
      int digit = *display % 10;
      *display /= 10;
      if (digit == tok->nums[0]) {
        digit = tok->nums[1];
      }
      res += digit * pow;
      pow *= 10;
    } while (*display > 0);
    *display = res;
  } break;

  case OCT: {
    int res = 0, pow = 1;
    while (*display > 0) {
      int digit = *display & 0x7;
      *display >>= 3;
      res += digit * pow;
      pow *= 10; // NOTE(nto): stored back into decimal representation
    }
    *display = res;
  } break;

  case BKSP:
    *display /= 10;
    break;
  }
}

void parse_input(String *str, Array(Token) *tokens) {
  int push_idx = 0;
  int idx = 0;

  /* NOTE(nto):
   * Optimistic parsing, there are just two files that I want to parse,
   * the input and the test input and are both well formed.
   */
  while (idx < str->size) {
    char ch = str->arr[idx++];
    if (ch == ' ' || ch == '\r' || ch == '\n') {
      continue;
    }
    Token *token = &tokens->arr[push_idx];
    switch (ch) {
    case '[':
      push_idx++;
      ch = str->arr[idx++];
      switch (ch) {
      case '0': case '1': case '2': case '3': case '4':
      case '5': case '6': case '7': case '8': case '9':
        token->nums[0] = (int)(ch - '0');

        if (str->arr[idx] == '-' && str->arr[idx + 1] == '>') {
          token->kind = ARROW;
          idx += 2;
          token->nums[1] = (int)(str->arr[idx++] - '0');
        }

        assert(str->arr[idx++] == ']');
        break;

      case '*':
        token->kind = MUL;
        token->nums[0] =  (int)(str->arr[idx++] - '0');
        assert(str->arr[idx++] == ']');
        break;

      case '/':
        token->kind = DIV;
        token->nums[0] =  (int)(str->arr[idx++] - '0');
        assert(str->arr[idx++] == ']');
        break;

      case 'o':
        token->kind = OCT;
        assert(str->arr[idx++] == 'c');
        assert(str->arr[idx++] == 't');
        assert(str->arr[idx++] == ']');
        break;

      case 'b':
        token->kind = BKSP;
        assert(str->arr[idx++] == 'k');
        assert(str->arr[idx++] == 's');
        assert(str->arr[idx++] == 'p');
        assert(str->arr[idx++] == ']');
        break;
      }

      break;
    default:
      assert(0 && "unexpected");
    }
  }

  tokens->size = push_idx;
}

int main () {
  String input = read_input_for_day(05);
  const int SIZE = 10;
  Token backing[SIZE];
  memset(backing, 0, sizeof(backing));
  Array(Token) tokens = {
    .is_heap_allocated = false,
    .size = SIZE,
    .arr = backing,
  };

  parse_input(&input, &tokens);
  print_tokens(&tokens);

  { // part 1
    Bit_Vector bv = make_bit_vector(1000000);
    set_bit(&bv, 0); // NOTE(nto): not needed

    int limit = -1;
    for (int i = 0; i < tokens.size; i++) {
      for (int j = 0; j < tokens.size; j++) {
        for (int k = 0; k < tokens.size; k++) {
          Display display = 0;
          run_instr(&display, &tokens.arr[i]);
          set_bit(&bv, display);
          limit = MAX(display, limit);

          run_instr(&display, &tokens.arr[j]);
          set_bit(&bv, display);
          limit = MAX(display, limit);

          run_instr(&display, &tokens.arr[k]);
          set_bit(&bv, display);
          limit = MAX(display, limit);
        }
      }
    }

    int sum = 0;

    for (int i = 0; i <= limit; i++) {
      if (test_bit(&bv, i)) {
        sum += i;
      }
    }
    delete_bit_vector(&bv);

    SOL1(05, "sum => %d\n", sum);
  }


  return 0;
}
