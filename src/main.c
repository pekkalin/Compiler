#include "tokenizer.h"
#include "parser.h"
#include <stdio.h>
#include <p_error.h>

int main(void) {
    const char *collatz = "var n = read_int();\n"
                          "print_int(n);\n"
                          "while n > 1 do {\n"
                          "  if n % 2 == 0 then {\n"
                          "    n = n / 2;\n"
                          "  } else {\n"
                          "    n = 3*n + 1;\n"
                          "  }\n"
                          "  print_int(n);\n"
                          "}\n";
    const char *faulsy = "if a > b then {d; x f }";
    const char *func_call = "if n % 2 == 0 then {\n"
                            "    n = n / 2;\n"
                            "  } else {\n"
                            "    n = 3*n + 1;\n"
                            "  }";

    const char *paren = "(a);(b);(c);";

    const char *vardecl = "var s 0; print_int(n)";

    const char *binop = "(a < f);(g > h)";

    const char *if_else_the = "if a < b then {print_int(4)} else {n = 3*n}";

    const char *blocks = "{b; h; j; g;}{g;u};";
    const char *blocks_and_exprs = "{{b; h; j; }}  (a < h) (d < j)";

    const char *basic_if = "if n > 3 then s else v";
    const char *basic_if_then_block = "if n > 3 then {s} else {v}";

    const char *whilee = "while n > 1 do {\n"
                         "  if n % 2 == 0 then {\n"
                         "    n = n / 2\n"
                         "  } else {\n"
                         "    n = 3*n + 1\n"
                         "  }\n"
                         "  }";
    const char *minusoneminus = "not not  2";

    TokenArray tokens = {0};
    ErrorArray errs = {0};
    tokenize(minusoneminus, &tokens, &errs);
    parse(&tokens, &errs);

    return 0;
}
