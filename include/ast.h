/*
 * ast.h
 * -----
 * Abstract Syntax Tree (AST) definitions for the example language.
 *
 * This header defines the core data structures that represent the parsed
 * program. The AST is constructed by the parser (see parser.c) and consumed
 * later by semantic analysis, optimization, or code generation phases.
 *
 * Author: Pekka Linna
 * Created: 2025
 *
 * Main concepts:
 *  - ExpressionKind enum: identifies the type of each AST node
 *  - LiteralKind enum: distinguishes between literal subtypes (int, bool, ...)
 *  - Expression struct: generic AST node with a union for different node types
 *  - Specialized node types: Literal, Identifier, BinaryOp, UnaryOp, IfExpr,
 *    WhileExpr, FunctionCall, VariableDecl, Block, UnitExpression
 *
 * Memory management:
 *  - Most AST nodes are heap-allocated
 *  - ExpressionArray provides a dynamic array for blocks and argument lists
 *
 * Notes:
 *  - AST nodes are purely structural, no evaluation logic is included here
 *  - For construction, visualization and traversal helpers, see ast_json.c, ast_visitor.c
 */

#ifndef AST_H
#define AST_H
#include <stddef.h>
#include <stdbool.h>
#include "token_types.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    EXPR_LITERAL,
    EXPR_IDENTIFIER,
    EXPR_BINARY,
    EXPR_UNARY,
    EXPR_IF,
    EXPR_WHILE,
    EXPR_FUNCTION_CALL,
    EXPR_VAR_DECL,
    EXPR_BLOCK,
    EXPR_UNIT,
    EXPR_ERROR
} ExpressionKind;

typedef enum {
    LIT_INT = 1,
    LIT_BOOL = 2
} LiteralKind;

typedef struct Expression Expression;

typedef struct UnitExpression {
    char unused; // TODO: fix
} UnitExpression;

typedef struct ExpressionArray {
    Expression **data;
    size_t size;
    size_t capacity;
} ExpressionArray;

typedef struct Block {
    ExpressionArray exprs;
} Block;

// Literal
typedef struct Literal {
    LiteralKind kind;
    union {
        long long i;
        bool b;
    } value;
} Literal;

typedef struct Identifier {
    char *name;
} Identifier;

typedef struct BinaryOp {
    char *op;
    Expression *left;
    Expression *right;
} BinaryOp;

typedef struct UnaryOp {
    char *op;
    Expression *operand;
} UnaryOp;

typedef struct IfExpression {
    Expression *cond;
    Block *then_block;
    Block *else_block;
} IfExpression;

typedef struct WhileExpression {
    Expression *cond;
    Block *do_block;
} WhileExpression;

typedef struct FunctionCall {
    char *name;
    ExpressionArray args;
} FunctionCall;

typedef struct VariableDecl {
    char *name;
    char *type_name; // Declared type, NULL if omitted
    Expression *initzr;
} VariableDecl;

struct Expression {
    ExpressionKind kind;
    Loc loc; // The operator of a binary expression, otherwise the first token
    union {
        VariableDecl *vardecl;
        Literal *lit;
        Identifier *ident;
        BinaryOp *binop;
        UnaryOp *unop;
        IfExpression *ifexpr;
        Block *block;
        FunctionCall *fcall;
        WhileExpression *whileexpr;
        UnitExpression *uexpr;
    } as;
};

#ifdef __cplusplus
}
#endif
#endif
