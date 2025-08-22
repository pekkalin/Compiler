#pragma once
#include "ast.h"

typedef struct AstVisitor {
    void *userdata;
    void (*pre)(struct AstVisitor *v, const Expression *e);
    void (*post)(struct AstVisitor *v, const Expression *e);
} AstVisitor;

void ast_walk_expr(AstVisitor *v, const Expression *e);
void ast_walk_block(AstVisitor *v, const Block *b);
