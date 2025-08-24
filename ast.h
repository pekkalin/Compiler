// parser.h
#ifndef AST_H
#define AST_H
#include <stddef.h>
#include <stdbool.h>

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
    EXPR_UNIT
} ExpressionKind;

typedef enum {
    LIT_INT = 1,
    LIT_BOOL = 2
} LiteralKind;

typedef struct Expression Expression;

typedef struct {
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
    Expression *initzr;

} VariableDecl;

struct Expression {
    ExpressionKind kind;
    union {

        VariableDecl *vardecl;
        // Literal
        Literal *lit;

        // Identifier
        Identifier *ident;

        // Binary op
        BinaryOp *binop;

        // Unary op
        UnaryOp *unop;

        // If expr
        IfExpression *ifexpr;

        // Block
        Block *block;

        // Function call
        FunctionCall *fcall;

        WhileExpression *whileexpr;

        UnitExpression *uexpr;

    } as;
};

#ifdef __cplusplus
}
#endif
#endif
