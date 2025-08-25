#include "ast_json.h"

void print_ast(const Expression *root) {
    ast_print_jsonln(root, /*pretty=*/true);
}
