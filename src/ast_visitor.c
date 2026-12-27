#include "ast_visitor.h"
#include <stddef.h>

void ast_walk_block(AstVisitor *v, const Block *b) {
    if (!b) {
        return;
    }

    for (size_t i = 0; i < b->exprs.size; ++i) {
        ast_walk_expr(v, b->exprs.data[i]);
    }
}

void ast_walk_expr(AstVisitor *v, const Expression *e) {
    if (!e) {
        return;
    }

    if (v && v->pre) {
        v->pre(v, e);
    }

    switch (e->kind) {
        case EXPR_LITERAL:
        case EXPR_IDENTIFIER:
            break;

        case EXPR_UNARY:
            ast_walk_expr(v, e->as.unop ? e->as.unop->operand : NULL);
            break;

        case EXPR_BINARY:
            if (e->as.binop) {
                ast_walk_expr(v, e->as.binop->left);
                ast_walk_expr(v, e->as.binop->right);
            }
            break;

        case EXPR_IF:
            if (e->as.ifexpr) {
                ast_walk_expr(v, e->as.ifexpr->cond);
                ast_walk_block(v, e->as.ifexpr->then_block);
                ast_walk_block(v, e->as.ifexpr->else_block);
            }
            break;

        case EXPR_WHILE:
            if (e->as.whileexpr) {
                ast_walk_expr(v, e->as.whileexpr->cond);
                ast_walk_block(v, e->as.whileexpr->do_block);
            }
            break;

        case EXPR_FUNCTION_CALL:
            if (e->as.fcall) {
                /* Jos callee olisi Expression*, käy sekin läpi:
                   ast_walk_expr(v, e->as.fcall->callee); */
                for (size_t i = 0; i < e->as.fcall->args.size; ++i) {
                    ast_walk_expr(v, e->as.fcall->args.data[i]);
                }
            }
            break;

        case EXPR_VAR_DECL:
            if (e->as.vardecl) {
                ast_walk_expr(v, e->as.vardecl->initzr);
            }
            break;

        case EXPR_BLOCK:
            ast_walk_block(v, e->as.block);
            break;

        default:
            break;
    }

    if (v && v->post) {
        v->post(v, e);
    }
}
