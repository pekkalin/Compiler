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

#ifdef __cplusplus
extern "C" {
#endif
#include "tokenizer.h"

typedef enum ErrorSeverity {
    SEV_ERRROR = 1,
    SEV_WARNING = 2
};

typedef enum ErrorPhase {
    ERR_LEX = 1,
    ERR_PARSE = 2
};

typedef struct Error {
    Loc loc;
    ErrorSeverity sev;
    ErrorPhase phase;
    char *msg;
    char *got;
    char *expected;
} Error;

#ifdef __cplusplus
}
#endif
#endif
