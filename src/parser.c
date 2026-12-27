/*
 * Parser implementation
 * ----------------------
 * This file implements a Pratt-style recursive descent parser for a small
 * expression-oriented language. The parser consumes a stream of tokens
 * (produced by the lexer) and builds an Abstract Syntax Tree (AST) that
 * represents the program structure.
 *
 * Author: Pekka Linna
 * Created: 2025
 *
 * Features:
 *  - Prefix parsing (literals, identifiers, parenthesized expressions,
 *    unary operators, if/else expressions, while loops, variable declarations).
 *  - Infix parsing (binary operators with proper precedence and associativity,
 *    assignment, comparisons, arithmetic, logical operators).
 *  - Block parsing with braces and semicolon handling.
 *  - Function call parsing with argument lists.
 *
 * Parsing strategy:
 *  - `nud` (null denotation) handles tokens that can start expressions.
 *  - `led` (left denotation) handles infix/postfix operators with a left-hand side.
 *  - Binding powers (`get_binding_power`) enforce operator precedence.
 *  - Expressions are parsed recursively until the token stream is exhausted
 *    or the binding power rules no longer apply.
 *
 * The result is an AST built from various node types (literals, identifiers,
 * binary/unary operations, control-flow constructs, blocks, function calls).
 *
 * See `ast.h` for the definition of the AST node structures.
 */

#include "parser.h"
#include <errno.h>
#include <stdio.h>
#include <stddef.h>
#include <string.h>
#include <stdbool.h>
#include <stdlib.h>
#include "ast.h"
#include "util.h"
#include "p_error.h"
#include "p_memory.h"

Token *peek(const TokenArray *tokens, size_t pos, int offset) {
    int i = pos + offset;

    if (i >= tokens->size) {
        return NULL;
    }

    return &tokens->data[i];
}

static Token *consume(const TokenArray *tokens, size_t *ppos) {
    if (*ppos >= tokens->size) {
        return NULL;
    }

    Token *t = peek(tokens, *ppos, 0);

    (*ppos)++;

    return t;
}

int get_binding_power(TokenType type) {
    switch (type) {
        case TOK_ASSIGN: return 10;
        case TOK_OR: return 20;
        case TOK_AND: return 30;
        case TOK_EQ: return 40;
        case TOK_NEQ: return 40;
        case TOK_LT: return 50;
        case TOK_GT: return 50;
        case TOK_LTE: return 50;
        case TOK_GTE: return 50;
        case TOK_PLUS: return 60;
        case TOK_MINUS: return 60;
        case TOK_STAR: return 70;
        case TOK_SLASH: return 70;
        case TOK_MOD: return 70;
        case TOK_COMMA: return 0;
        default: return 0;
    }
}

static Expression *parse_expression(const TokenArray *tokens, ErrorArray *errs, size_t *ppos, int bp);
static int expression_array_push(ExpressionArray *arr, Expression *expr);
static Expression *parse_var_decl(const TokenArray *tokens, ErrorArray *errs, size_t *ppos, Loc loc);

static Expression *create_expression(Loc loc) {
    Expression *expr = xcalloc(1, sizeof(Expression));
    expr->loc = loc;

    return expr;
}

static Expression *create_error_expr(Loc loc) {
    Expression *e = create_expression(loc);
    e->kind = EXPR_ERROR;

    return e;
}

static Expression *create_unit_expression(Loc loc) {
    Expression *expr = create_expression(loc);
    expr->kind = EXPR_UNIT;
    UnitExpression *uexpr = xcalloc(1, sizeof(*uexpr));
    expr->as.uexpr = uexpr;

    return expr;
}

static Expression *create_int_literal(const Token *t, ErrorArray *errs) {
    Expression *expr = create_expression(t->loc);
    Literal *lit = xcalloc(1, sizeof(Literal));
    lit->kind = LIT_INT;
    errno = 0;
    lit->value.i = strtoll(t->value, NULL, 10);

    if (errno == ERANGE) {
        push_error(errs, t->loc, "integer literal out of range", t->value, "64-bit signed integer", ERR_PARSE);
    }

    expr->kind = EXPR_LITERAL;
    expr->as.lit = lit;

    return expr;
}

static Expression *create_bool_literal(Loc loc, const char *text) {
    Expression *expr = create_expression(loc);
    Literal *lit = xcalloc(1, sizeof(Literal));
    lit->kind = LIT_BOOL;
    expr->kind = EXPR_LITERAL;

    if (strcmp(text, "true") == 0) {
        lit->value.b = true;
    } else if (strcmp(text, "false") == 0) {
        lit->value.b = false;
    }

    expr->as.lit = lit;

    return expr;
}

static Expression *create_identifier(Loc loc, char *value) {
    Expression *expr = create_expression(loc);
    Identifier *ident = xcalloc(1, sizeof(Identifier));
    ident->name = xstrdup(value);
    expr->kind = EXPR_IDENTIFIER;
    expr->as.ident = ident;

    return expr;
}

static Expression *create_binary_op(Loc loc, Expression *left, char *op, Expression *right) {
    Expression *expr = create_expression(loc);
    BinaryOp *bop = xcalloc(1, sizeof(BinaryOp));
    bop->left = left;
    bop->right = right;
    bop->op = op;
    expr->kind = EXPR_BINARY;
    expr->as.binop = bop;

    return expr;
}

static Expression *create_while_expression(Loc loc, Expression *cond, Block *doBlock) {
    Expression *expr = create_expression(loc);
    expr->kind = EXPR_WHILE;
    WhileExpression *whileExpr = xcalloc(1, sizeof(WhileExpression));
    whileExpr->cond = cond;
    whileExpr->do_block = doBlock;
    expr->as.whileexpr = whileExpr;

    return expr;
}

static Expression *create_unary_op(Loc loc, Expression *operand, char *op) {
    Expression *expr = create_expression(loc);
    expr->kind = EXPR_UNARY;
    UnaryOp *uop = xcalloc(1, sizeof(UnaryOp));
    uop->op = op;
    uop->operand = operand;
    expr->as.unop = uop;

    return expr;
}

static Block *create_block(void) {
    Block *b = xcalloc(1, sizeof *b);

    return b;
}

static Expression *create_block_expression(Loc loc, Block *b) {
    Expression *e = create_expression(loc);
    e->kind = EXPR_BLOCK;
    e->as.block = b;
    return e;
}

static void init_expr_array(ExpressionArray *arr, size_t mincap) {
    arr->size = 0;
    arr->capacity = mincap ? mincap : 4;
    arr->data = xcalloc(arr->capacity, sizeof *arr->data);
}

// Parses block contents and the closing '}'. The caller has already consumed the opening '{'.
static int parse_block(const TokenArray *tokens, ErrorArray *errs, size_t *ppos, Block *out_b) {
    bool trailing_semicolon = false;
    Loc end_loc;
    ExpressionArray expr_arr;
    init_expr_array(&expr_arr, 0);

    for (;;) {
        Token *t = peek(tokens, *ppos, 0);
        end_loc = t->loc;

        if (t->type == TOK_RBRACE) {
            consume(tokens, ppos);
            break; // End of the block
        }

        if (t->type == TOK_EOF) {
            push_error(errs, t->loc, "unexpected end of block", token_type_to_string(t->type), "'}'", ERR_PARSE);
            break;
        }

        expression_array_push(&expr_arr, parse_expression(tokens, errs, ppos, 0));
        trailing_semicolon = false;

        Token *after = peek(tokens, *ppos, 0);

        // Semicolon is optional after an expression ending in '}' and before the end of the block
        if (after->type != TOK_SEMICOLON && after->type != TOK_RBRACE && after->type != TOK_EOF && peek(tokens, *ppos, -1)->type != TOK_RBRACE) {
            push_error(errs, after->loc, "missing ';' between expressions", token_type_to_string(after->type), "';'", ERR_PARSE);
            // Try continue after sync
            panic(tokens, ppos, (TokenType[]) {TOK_SEMICOLON, TOK_RBRACE, TOK_LBRACE}, 3);
        }

        if (peek(tokens, *ppos, 0)->type == TOK_SEMICOLON) {
            consume(tokens, ppos);
            trailing_semicolon = true;
        }
    }

    // The value of an empty block, or of a block ending in ';', is unit
    if (expr_arr.size == 0 || trailing_semicolon) {
        expression_array_push(&expr_arr, create_unit_expression(end_loc));
    }

    out_b->exprs = expr_arr;

    return 0;
}

static Expression *create_var_decl(Loc loc, char *var_name) {
    Expression *expr = create_expression(loc);
    expr->kind = EXPR_VAR_DECL;

    VariableDecl *var_decl = xcalloc(1, sizeof(*var_decl));
    var_decl->name = xstrdup(var_name);
    expr->as.vardecl = var_decl;

    return expr;
}

static int expression_array_push(ExpressionArray *arr, Expression *expr) {
    if (arr->size == arr->capacity) {
        size_t new_cap = arr->capacity ? arr->capacity * 2 : 4;

        if (new_cap > SIZE_MAX / (sizeof *arr->data)) {
            return -1;
        }

        Expression **p = xrealloc(arr->data, new_cap * sizeof *arr->data);

        arr->data = p;
        arr->capacity = new_cap;
    }

    arr->data[arr->size++] = expr;

    return 0;
}

static Expression *create_function_call(Loc loc) {
    Expression *expr = create_expression(loc);
    FunctionCall *fcall = xcalloc(1, sizeof(*fcall));
    expr->kind = EXPR_FUNCTION_CALL;
    expr->as.fcall = fcall;

    return expr;
}

static Expression *parse_function_call(const TokenArray *tokens, ErrorArray *errs, size_t *ppos, Loc loc, char *func_name) {
    Expression *expr = create_function_call(loc);
    expr->as.fcall->name = xstrdup(func_name);
    Token *t = peek(tokens, *ppos, 0);

    if (!t || t->type == TOK_EOF) {
        push_error(errs, t ? t->loc : (Loc) {0}, "unexpected end of arg list", "EOF", "')'", ERR_PARSE);
        return expr;
    }

    // Empty arg list
    if (t->type == TOK_RPAREN) {
        consume(tokens, ppos);
        return expr;
    }

    // Loop argument list
    while (1) {
        t = peek(tokens, *ppos, 0);

        Expression *arg = parse_expression(tokens, errs, ppos, 0);

        if (arg->kind == EXPR_ERROR) {
            push_error(errs, t->loc, "parsing function arg failed", token_type_to_string(t->type), "expression", ERR_PARSE);
            // parse_expression has already consumed at least one token, unless we are at EOF
            panic(tokens, ppos, (TokenType[]) {TOK_COMMA, TOK_RPAREN, TOK_SEMICOLON, TOK_RBRACE, TOK_EOF}, 5);
        }

        expression_array_push(&expr->as.fcall->args, arg);

        t = peek(tokens, *ppos, 0);

        if (t->type == TOK_EOF || t->type == TOK_SEMICOLON || t->type == TOK_RBRACE) {
            // A failed argument has already been reported
            if (arg->kind != EXPR_ERROR) {
                push_error(errs, t->loc, "unexpected end of arg list", token_type_to_string(t->type), "',' or ')'", ERR_PARSE);
            }

            break;
        }

        if (t->type == TOK_COMMA) {
            consume(tokens, ppos);
            continue;
        }
        if (t->type == TOK_RPAREN) {
            consume(tokens, ppos);
            break;
        }

        push_error(errs, t->loc, "expected ',' or ')'", token_type_to_string(t->type), "',' or ')'", ERR_PARSE);
        size_t pos_before_panic = *ppos;

        panic(tokens, ppos, (TokenType[]) {TOK_COMMA, TOK_RPAREN, TOK_SEMICOLON, TOK_RBRACE, TOK_EOF}, 5);

        if (*ppos == pos_before_panic && t->type != TOK_EOF) {
            (*ppos)++;
        } else {
            if (peek(tokens, *ppos, 0)->type != TOK_EOF) {
                consume(tokens, ppos);
            }
        }

        break;
    }

    return expr;
}

static Expression *nud(const TokenArray *tokens, ErrorArray *errs, size_t *ppos, Token *t) {
    Loc loc = t->loc;

    switch (t->type) {
        case TOK_INT_LITERAL: return create_int_literal(t, errs);

        case TOK_BOOL_LITERAL: return create_bool_literal(loc, t->value);

        case TOK_IDENTIFIER: {

            Token *nxt = peek(tokens, *ppos, 0);

            if (nxt != NULL && nxt->type == TOK_LPAREN) {
                consume(tokens, ppos);
                return parse_function_call(tokens, errs, ppos, loc, t->value);
            }

            return create_identifier(loc, t->value);
        }

        case TOK_MINUS: {
            Expression *expr = parse_expression(tokens, errs, ppos, 80);
            char *op = "-";

            return create_unary_op(loc, expr, op);
        }

        case TOK_NOT: {
            Expression *expr = parse_expression(tokens, errs, ppos, 80);
            char *op = "not";

            return create_unary_op(loc, expr, op);
        }

        // For example (a > b)
        case TOK_LPAREN: {
            Expression *expr = parse_expression(tokens, errs, ppos, 0);
            if (expr->kind == EXPR_ERROR) {
                return expr;
            }

            t = peek(tokens, *ppos, 0);

            if (t->type != TOK_RPAREN) {
                push_error(errs, t->loc, "expected ')'", token_type_to_string(t->type), "')'", ERR_PARSE);
                panic(tokens, ppos, (TokenType[]) {TOK_SEMICOLON, TOK_EOF}, 2);
                return expr;
            }

            consume(tokens, ppos);

            return expr;
        }

        case TOK_IF: {
            IfExpression *if_expr = xcalloc(1, sizeof(IfExpression));
            Expression *cond = parse_expression(tokens, errs, ppos, 0);
            if_expr->cond = cond;
            Token *t = peek(tokens, *ppos, 0);

            if (t->type != TOK_THEN) {
                push_error(errs, t->loc, "expected then", token_type_to_string(t->type), "then", ERR_PARSE);
                panic(tokens, ppos, (TokenType[]) {TOK_EOF}, 1); // Go to the end

                return create_error_expr(loc);
            }

            // Consume then
            consume(tokens, ppos);

            Block *then_block = create_block();

            // Check left brace
            Token *lbrace = peek(tokens, *ppos, 0);

            if (lbrace->type == TOK_LBRACE) {
                consume(tokens, ppos); // '{'
                parse_block(tokens, errs, ppos, then_block);
            } else {
                // In AST 'then' is allways a block, even it would contain only one expressions.
                // Maybe it wouldn't need to be, but right now it is a design decision.
                Expression *then_expr = parse_expression(tokens, errs, ppos, 0);
                ExpressionArray exparr;
                init_expr_array(&exparr, 1);
                expression_array_push(&exparr, then_expr);
                then_block->exprs = exparr;
            }

            if_expr->then_block = then_block;

            // Peek else
            t = peek(tokens, *ppos, 0);

            // If we have else-block, it is not mandatory
            if (t->type == TOK_ELSE) {
                Block *else_block = create_block();
                // Consume else
                consume(tokens, ppos);
                // Peek left brace
                Token *lbrace = peek(tokens, *ppos, 0);

                if (lbrace->type == TOK_LBRACE) {
                    consume(tokens, ppos); // '{'
                    parse_block(tokens, errs, ppos, else_block);
                } else {
                    // In AST 'else' is allways a block, even it would contain only one expressions.
                    // Maybe it wouldn't need to be, but right now it is a design decision.
                    Expression *else_expr = parse_expression(tokens, errs, ppos, 0);
                    ExpressionArray exparr;
                    init_expr_array(&exparr, 1);
                    expression_array_push(&exparr, else_expr);
                    else_block->exprs = exparr;
                }

                if_expr->else_block = else_block;
            }

            Expression *expr = create_expression(loc);
            expr->kind = EXPR_IF;
            expr->as.ifexpr = if_expr;

            return expr;
        }

        case TOK_WHILE: {
            Expression *while_cond = parse_expression(tokens, errs, ppos, 0);

            // Check that next token is do
            Token *t = peek(tokens, *ppos, 0);

            if (t->type != TOK_DO) {
                push_error(errs, t->loc, "expected 'do'", token_type_to_string(t->type), "prefix", ERR_PARSE);
                panic(tokens, ppos, (TokenType[]) {TOK_EOF}, 1);
                return create_error_expr(loc);
            }

            // Consume do
            consume(tokens, ppos);

            Block *do_block = create_block();
            // Expression *do_block = NULL;

            // Check left brace
            Token *lbrace = peek(tokens, *ppos, 0);

            if (lbrace->type == TOK_LBRACE) {
                consume(tokens, ppos); // '{'
                parse_block(tokens, errs, ppos, do_block);
            } else {
                Expression *doexpr = parse_expression(tokens, errs, ppos, 0);
                ExpressionArray exparr;
                init_expr_array(&exparr, 1);
                expression_array_push(&exparr, doexpr);
                do_block->exprs = exparr;
            }

            Expression *while_expression = create_while_expression(loc, while_cond, do_block);

            return while_expression;
        }

        case TOK_LBRACE: {
            Block *block = create_block();
            parse_block(tokens, errs, ppos, block);

            return create_block_expression(loc, block);
        }

        case TOK_VAR: return parse_var_decl(tokens, errs, ppos, loc);

        default: {
            push_error(errs, t->loc, "unknown prefix", token_type_to_string(t->type), "prefix", ERR_PARSE);
            return create_error_expr(loc);
        }
    }
}

Expression *led(const TokenArray *tokens, ErrorArray *errs, Token *t, size_t *ppos, Expression *left) {
    char *op;

    switch (t->type) {
        case TOK_PLUS: op = "+"; break;
        case TOK_MINUS: op = "-"; break;
        case TOK_STAR: op = "*"; break;
        case TOK_SLASH: op = "/"; break;
        case TOK_MOD: op = "%"; break;
        case TOK_LT: op = "<"; break;
        case TOK_GT: op = ">"; break;
        case TOK_LTE: op = "<="; break;
        case TOK_GTE: op = ">="; break;
        case TOK_EQ: op = "=="; break;
        case TOK_NEQ: op = "!="; break;
        case TOK_ASSIGN: op = "="; break;
        case TOK_AND: op = "and"; break;
        case TOK_OR: op = "or"; break;
        default: {
            push_error(errs, t->loc, "invalid infix operator", t->value, "Valid ops: ('+', '-','*','/','%','<','>', '=','>=','==','!=','=','and','or')", ERR_PARSE);
            return create_error_expr(t->loc);
        }
    }

    // Consume operator
    consume(tokens, ppos);

    int bp = get_binding_power(t->type);

    // Assignment is right-associative
    if (t->type == TOK_ASSIGN) {
        bp--;

        if (left->kind != EXPR_IDENTIFIER && left->kind != EXPR_ERROR) {
            push_error(errs, t->loc, "invalid assignment target", token_type_to_string(t->type), "identifier before '='", ERR_PARSE);
        }
    }

    Expression *right = parse_expression(tokens, errs, ppos, bp);

    if (right->kind == EXPR_ERROR) {
        return right;
    }

    return create_binary_op(t->loc, left, op, right);
}

static Expression *parse_expression(const TokenArray *tokens, ErrorArray *errs, size_t *ppos, int rbp) {
    Token *t = peek(tokens, *ppos, 0);

    if (t->type == TOK_EOF) {
        push_error(errs, t->loc, "unexpected end of expression", token_type_to_string(t->type), "expression", ERR_PARSE);
        return create_error_expr(t->loc);
    }

    consume(tokens, ppos);
    Expression *left = nud(tokens, errs, ppos, t);
    t = peek(tokens, *ppos, 0);

    while ((t = peek(tokens, *ppos, 0)) && t->type != TOK_EOF && get_binding_power(t->type) > rbp) {
        left = led(tokens, errs, t, ppos, left);
    }

    return left;
}

static Expression *parse_var_decl(const TokenArray *tokens, ErrorArray *errs, size_t *ppos, Loc loc) {
    Token *t = peek(tokens, *ppos, 0);

    if (t->type != TOK_IDENTIFIER) {
        push_error(errs, t->loc, "expected identifier", token_type_to_string(t->type), "identifier", ERR_PARSE);
        panic(tokens, ppos, (TokenType[]) {TOK_SEMICOLON, TOK_RBRACE, TOK_EOF}, 3);

        return create_error_expr(loc);
    }

    Expression *var_decl = create_var_decl(loc, t->value);

    consume(tokens, ppos);

    t = peek(tokens, *ppos, 0);

    // Optional type annotation
    if (t->type == TOK_COLON) {
        consume(tokens, ppos);
        t = peek(tokens, *ppos, 0);

        if (t->type != TOK_TYPE) {
            push_error(errs, t->loc, "expected type after ':'", token_type_to_string(t->type), "type", ERR_PARSE);
            panic(tokens, ppos, (TokenType[]) {TOK_SEMICOLON, TOK_RBRACE, TOK_EOF}, 3);

            return create_error_expr(loc);
        }

        var_decl->as.vardecl->type_name = xstrdup(t->value);
        consume(tokens, ppos);
        t = peek(tokens, *ppos, 0);
    }

    if (t->type != TOK_ASSIGN) {
        push_error(errs, t->loc, "expected '=' after variable declaration", token_type_to_string(t->type), "'='", ERR_PARSE);
        panic(tokens, ppos, (TokenType[]) {TOK_SEMICOLON, TOK_RBRACE, TOK_EOF}, 3);

        return create_error_expr(loc);
    }
    // Consume assign
    consume(tokens, ppos);

    Expression *initzr = parse_expression(tokens, errs, ppos, 0);

    var_decl->as.vardecl->initzr = initzr;

    return var_decl;
}

Expression *parse(TokenArray *tokens, ErrorArray *errs) {
    size_t pos = 0;
    Block *top_level_block = NULL;
    ExpressionArray top_level_expr_arr = {0};
    Expression *top_level_expr = NULL;
    init_expr_array(&top_level_expr_arr, 2);

    while (peek(tokens, pos, 0)->type != TOK_EOF) {
        expression_array_push(&top_level_expr_arr, parse_expression(tokens, errs, &pos, 0));

        Token *t = peek(tokens, pos, 0);

        if (t->type == TOK_SEMICOLON) {
            consume(tokens, &pos);

            // Program ending in ';' has the value unit
            if (peek(tokens, pos, 0)->type == TOK_EOF) {
                expression_array_push(&top_level_expr_arr, create_unit_expression(t->loc));
            }
        } else if (t->type != TOK_EOF && peek(tokens, pos, -1)->type != TOK_RBRACE) {
            push_error(errs, t->loc, "expected semicolon", t->value, "';'", ERR_PARSE);
        }
    }

    if (top_level_expr_arr.size > 1) {
        top_level_block = create_block();
        top_level_block->exprs = top_level_expr_arr;
        top_level_expr = create_block_expression(top_level_expr_arr.data[0]->loc, top_level_block);
        top_level_expr->kind = EXPR_BLOCK;
    } else {
        top_level_expr = top_level_expr_arr.data[0];
    }

    return top_level_expr;
}
