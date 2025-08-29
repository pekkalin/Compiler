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

    TokenArray tokens = {0};
    ErrorArray errs = {0};
    tokenize(paren, &tokens, &errs);
    parse(&tokens, &errs);

    return 0;
}
