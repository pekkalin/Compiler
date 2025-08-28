#pragma once
#include <stdio.h>
#include <stdbool.h>
#include "ast.h"
#include "p_error.h" // ErrorArray, ParseError

void ast_print_json(const Expression *root, FILE *out, bool pretty);
void ast_print_errors_json(const ErrorArray *errs, FILE *out, bool pretty);
void ast_print_result_json(const Expression *root, const ErrorArray *errs, FILE *out, bool pretty);

static inline void ast_print_jsonln(const Expression *root, bool pretty) {
    ast_print_json(root, stdout, pretty);
    fputc('\n', stdout);
}
