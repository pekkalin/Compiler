/*
 * Tree-walking interpreter, see section 2 of SPECIFICATION.md.
 *
 * Every eval function returns false on a runtime error, in which case the
 * message and its location have been stored in the interpreter's error and
 * evaluation must stop.
 */
#include "interpreter.h"
#include <ctype.h>
#include <errno.h>
#include <stdarg.h>
#include <stdlib.h>
#include <string.h>
#include "p_memory.h"

typedef struct Local {
    const char *name; // Owned by the AST, or a string literal
    Value value;
    struct Local *next;
} Local;

typedef struct Context {
    Local *locals;
    struct Context *parent;
} Context;

typedef struct Interpreter {
    FILE *in;
    FILE *out;
    RuntimeError *err;
} Interpreter;

static const Value UNIT = {.kind = VAL_UNIT};

static bool eval(Interpreter *in, Context *ctx, const Expression *e, Value *out);

static Value int_value(int64_t i) {
    return (Value) {.kind = VAL_INT, .as.i = i};
}

static Value bool_value(bool b) {
    return (Value) {.kind = VAL_BOOL, .as.b = b};
}

static const char *kind_name(ValueKind kind) {
    switch (kind) {
        case VAL_UNIT: return "Unit";
        case VAL_INT: return "Int";
        case VAL_BOOL: return "Bool";
        case VAL_FUNCTION: return "function";
    }

    return "unknown";
}

static bool fail(Interpreter *in, Loc loc, const char *fmt, ...) {
    va_list args;
    va_start(args, fmt);
    vsnprintf(in->err->msg, sizeof in->err->msg, fmt, args);
    va_end(args);
    in->err->loc = loc;

    return false;
}

/* ---- Context ---- */

static Local *find_local(const Context *ctx, const char *name) {
    for (Local *l = ctx->locals; l; l = l->next) {
        if (strcmp(l->name, name) == 0) {
            return l;
        }
    }

    return NULL;
}

// Nearest definition, searching outward through the parents
static Local *lookup(const Context *ctx, const char *name) {
    for (; ctx; ctx = ctx->parent) {
        Local *l = find_local(ctx, name);

        if (l) {
            return l;
        }
    }

    return NULL;
}

static void define(Context *ctx, const char *name, Value value) {
    Local *l = xmalloc(sizeof *l);
    *l = (Local) {.name = name, .value = value, .next = ctx->locals};
    ctx->locals = l;
}

static void context_free(Context *ctx) {
    while (ctx->locals) {
        Local *next = ctx->locals->next;
        free(ctx->locals);
        ctx->locals = next;
    }
}

/* ---- Evaluation ---- */

static bool eval_bool(Interpreter *in, Context *ctx, const Expression *e, const char *what, bool *out) {
    Value v;

    if (!eval(in, ctx, e, &v)) {
        return false;
    }

    if (v.kind != VAL_BOOL) {
        return fail(in, e->loc, "%s must be Bool, got %s", what, kind_name(v.kind));
    }

    *out = v.as.b;

    return true;
}

static bool eval_block(Interpreter *in, Context *parent, const Block *b, Value *out) {
    Context ctx = {.locals = NULL, .parent = parent};
    bool ok = true;
    *out = UNIT;

    for (size_t i = 0; ok && i < b->exprs.size; i++) {
        ok = eval(in, &ctx, b->exprs.data[i], out);
    }

    context_free(&ctx);

    return ok;
}

static bool eval_unary(Interpreter *in, Context *ctx, Loc loc, const UnaryOp *u, Value *out) {
    Value v;

    if (strcmp(u->op, "not") == 0) {
        bool b;

        if (!eval_bool(in, ctx, u->operand, "operand of 'not'", &b)) {
            return false;
        }

        *out = bool_value(!b);

        return true;
    }

    if (!eval(in, ctx, u->operand, &v)) {
        return false;
    }

    if (v.kind != VAL_INT) {
        return fail(in, u->operand->loc, "operand of unary '-' must be Int, got %s", kind_name(v.kind));
    }

    if (v.as.i == INT64_MIN) {
        return fail(in, loc, "integer overflow in unary '-'");
    }

    *out = int_value(-v.as.i);

    return true;
}

static bool eval_assign(Interpreter *in, Context *ctx, const BinaryOp *b, Value *out) {
    if (b->left->kind != EXPR_IDENTIFIER) {
        return fail(in, b->left->loc, "left side of '=' must be an identifier");
    }

    if (!eval(in, ctx, b->right, out)) {
        return false;
    }

    const char *name = b->left->as.ident->name;
    Local *l = lookup(ctx, name);

    if (!l) {
        return fail(in, b->left->loc, "assignment to undefined variable '%s'", name);
    }

    l->value = *out;

    return true;
}

static bool eval_equality(Interpreter *in, Loc loc, const char *op, Value l, Value r, Value *out) {
    bool equal = true; // All units are equal

    if (l.kind != r.kind || l.kind == VAL_FUNCTION) {
        return fail(in, loc, "cannot compare %s and %s with '%s'", kind_name(l.kind), kind_name(r.kind), op);
    }

    if (l.kind == VAL_INT) {
        equal = l.as.i == r.as.i;
    } else if (l.kind == VAL_BOOL) {
        equal = l.as.b == r.as.b;
    }

    *out = bool_value(op[0] == '=' ? equal : !equal);

    return true;
}

static bool eval_int_op(Interpreter *in, Loc loc, const char *op, int64_t l, int64_t r, Value *out) {
    int64_t res = 0;
    bool overflow = false;

    if (strcmp(op, "<") == 0) {
        *out = bool_value(l < r);
        return true;
    }
    if (strcmp(op, "<=") == 0) {
        *out = bool_value(l <= r);
        return true;
    }
    if (strcmp(op, ">") == 0) {
        *out = bool_value(l > r);
        return true;
    }
    if (strcmp(op, ">=") == 0) {
        *out = bool_value(l >= r);
        return true;
    }

    if ((op[0] == '/' || op[0] == '%') && r == 0) {
        return fail(in, loc, "division by zero in '%s'", op);
    }

    switch (op[0]) {
        case '+': overflow = __builtin_add_overflow(l, r, &res); break;
        case '-': overflow = __builtin_sub_overflow(l, r, &res); break;
        case '*': overflow = __builtin_mul_overflow(l, r, &res); break;
        case '/':
            overflow = l == INT64_MIN && r == -1;
            res = overflow ? 0 : l / r;
            break;
        case '%': res = r == -1 ? 0 : l % r; break; // INT64_MIN % -1 is undefined in C
        default: return fail(in, loc, "unknown operator '%s'", op);
    }

    if (overflow) {
        return fail(in, loc, "integer overflow in '%s'", op);
    }

    *out = int_value(res);

    return true;
}

static bool eval_binary(Interpreter *in, Context *ctx, Loc loc, const BinaryOp *b, Value *out) {
    const char *op = b->op;

    if (strcmp(op, "=") == 0) {
        return eval_assign(in, ctx, b, out);
    }

    bool is_and = strcmp(op, "and") == 0;

    if (is_and || strcmp(op, "or") == 0) {
        const char *what = is_and ? "operand of 'and'" : "operand of 'or'";
        bool v;

        if (!eval_bool(in, ctx, b->left, what, &v)) {
            return false;
        }

        // Short circuit: the right side matters only if the left one did not decide the result
        if (v == is_and && !eval_bool(in, ctx, b->right, what, &v)) {
            return false;
        }

        *out = bool_value(v);

        return true;
    }

    Value l, r;

    if (!eval(in, ctx, b->left, &l) || !eval(in, ctx, b->right, &r)) {
        return false;
    }

    if (strcmp(op, "==") == 0 || strcmp(op, "!=") == 0) {
        return eval_equality(in, loc, op, l, r, out);
    }

    if (l.kind != VAL_INT || r.kind != VAL_INT) {
        return fail(in, loc, "operands of '%s' must be Int, got %s and %s", op, kind_name(l.kind), kind_name(r.kind));
    }

    return eval_int_op(in, loc, op, l.as.i, r.as.i, out);
}

static bool eval_if(Interpreter *in, Context *ctx, const IfExpression *e, Value *out) {
    bool cond;

    if (!eval_bool(in, ctx, e->cond, "condition of 'if'", &cond)) {
        return false;
    }

    if (e->else_block) {
        return eval_block(in, ctx, cond ? e->then_block : e->else_block, out);
    }

    if (cond && !eval_block(in, ctx, e->then_block, out)) {
        return false;
    }

    *out = UNIT;

    return true;
}

static bool eval_while(Interpreter *in, Context *ctx, const WhileExpression *e, Value *out) {
    for (;;) {
        bool cond;

        if (!eval_bool(in, ctx, e->cond, "condition of 'while'", &cond)) {
            return false;
        }

        if (!cond) {
            *out = UNIT;
            return true;
        }

        if (!eval_block(in, ctx, e->do_block, out)) {
            return false;
        }
    }
}

static bool eval_var_decl(Interpreter *in, Context *ctx, Loc loc, const VariableDecl *d, Value *out) {
    Value v;

    if (!eval(in, ctx, d->initzr, &v)) {
        return false;
    }

    if (find_local(ctx, d->name)) {
        return fail(in, loc, "variable '%s' is already declared in this block", d->name);
    }

    define(ctx, d->name, v);
    *out = UNIT;

    return true;
}

/* ---- Built-in functions ---- */

static bool read_int(Interpreter *in, Loc loc, Value *out) {
    char *line = NULL;
    size_t cap = 0;

    if (getline(&line, &cap, in->in) < 0) {
        free(line);
        return fail(in, loc, "read_int: unexpected end of input");
    }

    char *end;
    errno = 0;
    long long v = strtoll(line, &end, 10);
    bool ok = end != line && errno != ERANGE;

    while (isspace((unsigned char) *end)) {
        end++;
    }

    ok = ok && *end == '\0';
    free(line);

    if (!ok) {
        return fail(in, loc, "read_int: input is not a 64-bit integer");
    }

    *out = int_value(v);

    return true;
}

static bool call_builtin(Interpreter *in, BuiltinFunction fn, Loc loc, const FunctionCall *c, const Value *arg, Value *out) {
    size_t arity = fn == FN_READ_INT ? 0 : 1;

    if (c->args.size != arity) {
        return fail(in, loc, "'%s' expects %zu argument(s), got %zu", c->name, arity, c->args.size);
    }

    if (fn == FN_READ_INT) {
        return read_int(in, loc, out);
    }

    ValueKind expected = fn == FN_PRINT_INT ? VAL_INT : VAL_BOOL;

    if (arg->kind != expected) {
        return fail(in, c->args.data[0]->loc, "argument of '%s' must be %s, got %s", c->name, kind_name(expected), kind_name(arg->kind));
    }

    if (fn == FN_PRINT_INT) {
        fprintf(in->out, "%lld\n", (long long) arg->as.i);
    } else {
        fprintf(in->out, "%s\n", arg->as.b ? "true" : "false");
    }

    *out = UNIT;

    return true;
}

static bool eval_call(Interpreter *in, Context *ctx, Loc loc, const FunctionCall *c, Value *out) {
    const Local *l = lookup(ctx, c->name);

    if (!l) {
        return fail(in, loc, "undefined function '%s'", c->name);
    }

    if (l->value.kind != VAL_FUNCTION) {
        return fail(in, loc, "'%s' is not a function", c->name);
    }

    // Evaluating the arguments may reassign the callee, so take its value first
    BuiltinFunction fn = l->value.as.fn;
    Value first = UNIT; // No built-in takes more than one argument

    for (size_t i = 0; i < c->args.size; i++) {
        Value v;

        if (!eval(in, ctx, c->args.data[i], &v)) {
            return false;
        }

        if (i == 0) {
            first = v;
        }
    }

    return call_builtin(in, fn, loc, c, &first, out);
}

static bool eval(Interpreter *in, Context *ctx, const Expression *e, Value *out) {
    switch (e->kind) {
        case EXPR_LITERAL:
            *out = e->as.lit->kind == LIT_INT ? int_value(e->as.lit->value.i) : bool_value(e->as.lit->value.b);
            return true;

        case EXPR_IDENTIFIER: {
            const Local *l = lookup(ctx, e->as.ident->name);

            if (!l) {
                return fail(in, e->loc, "undefined variable '%s'", e->as.ident->name);
            }

            *out = l->value;

            return true;
        }

        case EXPR_UNIT: *out = UNIT; return true;
        case EXPR_UNARY: return eval_unary(in, ctx, e->loc, e->as.unop, out);
        case EXPR_BINARY: return eval_binary(in, ctx, e->loc, e->as.binop, out);
        case EXPR_IF: return eval_if(in, ctx, e->as.ifexpr, out);
        case EXPR_WHILE: return eval_while(in, ctx, e->as.whileexpr, out);
        case EXPR_FUNCTION_CALL: return eval_call(in, ctx, e->loc, e->as.fcall, out);
        case EXPR_VAR_DECL: return eval_var_decl(in, ctx, e->loc, e->as.vardecl, out);
        case EXPR_BLOCK: return eval_block(in, ctx, e->as.block, out);
        case EXPR_ERROR: break;
    }

    return fail(in, e->loc, "cannot evaluate a program with syntax errors");
}

bool interpret(const Expression *root, FILE *in, FILE *out, Value *result, RuntimeError *err) {
    Interpreter interp = {.in = in, .out = out, .err = err};
    Context globals = {0};
    *result = UNIT;

    define(&globals, "print_int", (Value) {.kind = VAL_FUNCTION, .as.fn = FN_PRINT_INT});
    define(&globals, "print_bool", (Value) {.kind = VAL_FUNCTION, .as.fn = FN_PRINT_BOOL});
    define(&globals, "read_int", (Value) {.kind = VAL_FUNCTION, .as.fn = FN_READ_INT});

    // An empty source file has no root expression
    bool ok = !root || eval(&interp, &globals, root, result);
    context_free(&globals);

    return ok;
}
