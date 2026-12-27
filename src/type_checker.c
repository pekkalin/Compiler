/*
 * Type checker, see section 4 of SPECIFICATION.md.
 *
 * Every check function stores the type of the expression in 'out'. On a type
 * error it returns false, and checking stops there.
 */
#include "type_checker.h"
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "p_memory.h"
#include "typedefs.h"

typedef struct Function {
    const char *name;
    size_t arity; // At most one
    Type param;
    Type result;
} Function;

static const Function BUILTINS[] = {
    {"print_int", 1, INT_TYPE, UNIT_TYPE},
    {"print_bool", 1, BOOL_TYPE, UNIT_TYPE},
    {"read_int", 0, UNIT_TYPE, INT_TYPE},
};

typedef struct Local {
    const char *name; // Owned by the AST, or a string literal
    Type type;
    const Function *fn; // Set if type is FUNC_TYPE
    struct Local *next;
} Local;

typedef struct Scope {
    Local *locals;
    struct Scope *parent;
    TypeError *err;
} Scope;

static bool check(Scope *scope, const Expression *e, Type *out);

static const char *type_name(Type type) {
    switch (type) {
        case INT_TYPE: return "Int";
        case BOOL_TYPE: return "Bool";
        case UNIT_TYPE: return "Unit";
        case FUNC_TYPE: return "function";
    }

    return "unknown";
}

static Type type_from_name(const char *name) {
    if (strcmp(name, "Int") == 0) {
        return INT_TYPE;
    }

    return strcmp(name, "Bool") == 0 ? BOOL_TYPE : UNIT_TYPE;
}

static bool fail(const Scope *scope, Loc loc, const char *fmt, ...) {
    va_list args;
    va_start(args, fmt);
    vsnprintf(scope->err->msg, sizeof scope->err->msg, fmt, args);
    va_end(args);
    scope->err->loc = loc;

    return false;
}

/* ---- Scopes ---- */

static const Local *find_local(const Scope *scope, const char *name) {
    for (const Local *l = scope->locals; l; l = l->next) {
        if (strcmp(l->name, name) == 0) {
            return l;
        }
    }

    return NULL;
}

static const Local *lookup(const Scope *scope, const char *name) {
    for (; scope; scope = scope->parent) {
        const Local *l = find_local(scope, name);

        if (l) {
            return l;
        }
    }

    return NULL;
}

static void define(Scope *scope, const char *name, Type type, const Function *fn) {
    Local *l = xmalloc(sizeof *l);
    *l = (Local) {.name = name, .type = type, .fn = fn, .next = scope->locals};
    scope->locals = l;
}

static void scope_free(Scope *scope) {
    while (scope->locals) {
        Local *next = scope->locals->next;
        free(scope->locals);
        scope->locals = next;
    }
}

/* ---- Expressions ---- */

static bool expect(Scope *scope, const Expression *e, Type expected, const char *what) {
    Type type;

    if (!check(scope, e, &type)) {
        return false;
    }

    if (type != expected) {
        return fail(scope, e->loc, "%s must be %s, got %s", what, type_name(expected), type_name(type));
    }

    return true;
}

static bool check_block(Scope *parent, const Block *b, Type *out) {
    Scope scope = {.parent = parent, .err = parent->err};
    bool ok = true;
    *out = UNIT_TYPE;

    for (size_t i = 0; ok && i < b->exprs.size; i++) {
        ok = check(&scope, b->exprs.data[i], out);
    }

    scope_free(&scope);

    return ok;
}

static bool check_variable(const Scope *scope, const Expression *e, Type *out) {
    const char *name = e->as.ident->name;
    const Local *l = lookup(scope, name);

    if (!l) {
        return fail(scope, e->loc, "undefined variable '%s'", name);
    }

    if (l->type == FUNC_TYPE) {
        return fail(scope, e->loc, "function '%s' can only be called", name);
    }

    *out = l->type;

    return true;
}

static bool check_unary(Scope *scope, const UnaryOp *u, Type *out) {
    bool is_not = strcmp(u->op, "not") == 0;
    *out = is_not ? BOOL_TYPE : INT_TYPE;

    return expect(scope, u->operand, *out, is_not ? "operand of 'not'" : "operand of unary '-'");
}

static bool check_binary(Scope *scope, const Expression *e, Type *out) {
    const BinaryOp *b = e->as.binop;
    const char *op = b->op;
    bool is_assign = strcmp(op, "=") == 0;

    if (is_assign || strcmp(op, "==") == 0 || strcmp(op, "!=") == 0) {
        Type left, right;

        if (is_assign && b->left->kind != EXPR_IDENTIFIER) {
            return fail(scope, b->left->loc, "left side of '=' must be an identifier");
        }

        if (!check(scope, b->left, &left) || !check(scope, b->right, &right)) {
            return false;
        }

        if (left != right) {
            return fail(scope, e->loc, "operands of '%s' must have the same type, got %s and %s", op, type_name(left), type_name(right));
        }

        *out = is_assign ? left : BOOL_TYPE;

        return true;
    }

    bool is_logical = strcmp(op, "and") == 0 || strcmp(op, "or") == 0;
    bool is_comparison = op[0] == '<' || op[0] == '>';
    Type operand = is_logical ? BOOL_TYPE : INT_TYPE;
    char what[32];
    snprintf(what, sizeof what, "operand of '%s'", op);
    *out = is_logical || is_comparison ? BOOL_TYPE : INT_TYPE;

    return expect(scope, b->left, operand, what) && expect(scope, b->right, operand, what);
}

static bool check_if(Scope *scope, const IfExpression *e, Type *out) {
    Type then_type, else_type;

    if (!expect(scope, e->cond, BOOL_TYPE, "condition of 'if'") || !check_block(scope, e->then_block, &then_type)) {
        return false;
    }

    if (!e->else_block) {
        *out = UNIT_TYPE;
        return true;
    }

    if (!check_block(scope, e->else_block, &else_type)) {
        return false;
    }

    if (then_type != else_type) {
        // The parser never produces an empty block
        const ExpressionArray *exprs = &e->else_block->exprs;
        Loc loc = exprs->data[exprs->size - 1]->loc;

        return fail(scope, loc, "branches of 'if' must have the same type, got %s and %s", type_name(then_type), type_name(else_type));
    }

    *out = then_type;

    return true;
}

static bool check_while(Scope *scope, const WhileExpression *e, Type *out) {
    Type body;

    if (!expect(scope, e->cond, BOOL_TYPE, "condition of 'while'") || !check_block(scope, e->do_block, &body)) {
        return false;
    }

    *out = UNIT_TYPE;

    return true;
}

static bool check_var_decl(Scope *scope, const Expression *e, Type *out) {
    const VariableDecl *d = e->as.vardecl;
    Type type;

    if (!check(scope, d->initzr, &type)) {
        return false;
    }

    if (d->type_name && type != type_from_name(d->type_name)) {
        return fail(scope, d->initzr->loc, "variable '%s' is declared as %s, got %s", d->name, d->type_name, type_name(type));
    }

    if (find_local(scope, d->name)) {
        return fail(scope, e->loc, "variable '%s' is already declared in this block", d->name);
    }

    define(scope, d->name, type, NULL);
    *out = UNIT_TYPE;

    return true;
}

static bool check_call(Scope *scope, const Expression *e, Type *out) {
    const FunctionCall *c = e->as.fcall;
    const Local *l = lookup(scope, c->name);

    if (!l) {
        return fail(scope, e->loc, "undefined function '%s'", c->name);
    }

    if (l->type != FUNC_TYPE) {
        return fail(scope, e->loc, "'%s' is not a function", c->name);
    }

    if (c->args.size != l->fn->arity) {
        return fail(scope, e->loc, "'%s' expects %zu argument(s), got %zu", c->name, l->fn->arity, c->args.size);
    }

    *out = l->fn->result;

    return c->args.size == 0 || expect(scope, c->args.data[0], l->fn->param, "argument");
}

static bool check(Scope *scope, const Expression *e, Type *out) {
    switch (e->kind) {
        case EXPR_LITERAL: *out = e->as.lit->kind == LIT_INT ? INT_TYPE : BOOL_TYPE; return true;
        case EXPR_UNIT: *out = UNIT_TYPE; return true;
        case EXPR_IDENTIFIER: return check_variable(scope, e, out);
        case EXPR_UNARY: return check_unary(scope, e->as.unop, out);
        case EXPR_BINARY: return check_binary(scope, e, out);
        case EXPR_IF: return check_if(scope, e->as.ifexpr, out);
        case EXPR_WHILE: return check_while(scope, e->as.whileexpr, out);
        case EXPR_FUNCTION_CALL: return check_call(scope, e, out);
        case EXPR_VAR_DECL: return check_var_decl(scope, e, out);
        case EXPR_BLOCK: return check_block(scope, e->as.block, out);
        case EXPR_ERROR: break;
    }

    return fail(scope, e->loc, "cannot check a program with syntax errors");
}

bool type_check(const Expression *root, TypeError *err) {
    Scope globals = {.err = err};
    Type type;

    for (size_t i = 0; i < sizeof BUILTINS / sizeof BUILTINS[0]; i++) {
        define(&globals, BUILTINS[i].name, FUNC_TYPE, &BUILTINS[i]);
    }

    // An empty source file has no root expression
    bool ok = !root || check(&globals, root, &type);
    scope_free(&globals);

    return ok;
}
