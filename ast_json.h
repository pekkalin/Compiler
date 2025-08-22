#pragma once
#include <stdio.h>
#include <stdbool.h>
#include "ast.h"

void ast_print_json(const Expression *root, FILE *out, bool pretty);

static inline void ast_print_jsonln(const Expression *root, bool pretty) {
    ast_print_json(root, stdout, pretty);
    fputc('\n', stdout);
}
