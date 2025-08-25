#include "ast_json.h"
#include <ctype.h>
#include <string.h>

static void put_indent(FILE *out, int n) {
    while (n-- > 0)
        fputc(' ', out);
}

static void print_esc_str(FILE *out, const char *s) {
    fputc('"', out);
    if (s) {
        for (const unsigned char *p = (const unsigned char *) s; *p; ++p) {
            unsigned char c = *p;
            switch (c) {
                case '\\':
                    fputs("\\\\", out);
                    break;
                case '\"':
                    fputs("\\\"", out);
                    break;
                case '\n':
                    fputs("\\n", out);
                    break;
                case '\r':
                    fputs("\\r", out);
                    break;
                case '\t':
                    fputs("\\t", out);
                    break;
                default:
                    if (c < 0x20) {
                        fprintf(out, "\\u%04x", c);
                    } else {
                        fputc(c, out);
                    }
            }
        }
    }
    fputc('"', out);
}

static void print_expr_json(const Expression *e, FILE *out, int ind, bool pretty);

static void print_expr_array(FILE *out, const ExpressionArray *arr, int ind, bool pretty) {
    fputc('[', out);
    if (arr && arr->size) {
        if (pretty)
            fputc('\n', out);
        for (size_t i = 0; i < arr->size; ++i) {
            if (pretty)
                put_indent(out, ind + 2);
            print_expr_json(arr->data[i], out, ind + 2, pretty);
            if (i + 1 < arr->size)
                fputc(',', out);
            if (pretty)
                fputc('\n', out);
        }
        if (pretty)
            put_indent(out, ind);
    }
    fputc(']', out);
}

static void print_block_json(const Block *b, FILE *out, int ind, bool pretty) {
    fputc('{', out);
    if (pretty)
        fputc('\n', out);
    if (pretty)
        put_indent(out, ind + 2);
    fputs("\"type\":\"Block\",\"exprs\":", out);
    print_expr_array(out, b ? &b->exprs : NULL, ind + 2, pretty);
    if (pretty) {
        fputc('\n', out);
        put_indent(out, ind);
    }
    fputc('}', out);
}

static void print_if_json(const IfExpression *ife, FILE *out, int ind, bool pretty) {
    fputc('{', out);
    if (pretty)
        fputc('\n', out);

    if (pretty)
        put_indent(out, ind + 2);
    fputs("\"type\":\"If\",\"cond\":", out);
    print_expr_json(ife ? ife->cond : NULL, out, ind + 2, pretty);
    fputc(',', out);
    if (pretty)
        fputc('\n', out);

    if (pretty)
        put_indent(out, ind + 2);
    fputs("\"then\":", out);
    if (ife && ife->then_block) {
        print_block_json(ife->then_block, out, ind + 2, pretty);
    }

    if (ife && ife->else_block) {
        fputc(',', out);
        if (pretty)
            fputc('\n', out);
        if (pretty)
            put_indent(out, ind + 2);
        fputs("\"else\":", out);
        print_block_json(ife->else_block, out, ind + 2, pretty);
    }

    if (pretty) {
        fputc('\n', out);
        put_indent(out, ind);
    }
    fputc('}', out);
}

static void print_while_json(const WhileExpression *w, FILE *out, int ind, bool pretty) {
    fputc('{', out);
    if (pretty)
        fputc('\n', out);

    if (pretty)
        put_indent(out, ind + 2);
    fputs("\"type\":\"While\",\"cond\":", out);
    print_expr_json(w ? w->cond : NULL, out, ind + 2, pretty);
    fputc(',', out);
    if (pretty)
        fputc('\n', out);

    if (pretty)
        put_indent(out, ind + 2);
    fputs("\"do\":", out);
    if (w && w->do_block) {
        print_block_json(w->do_block, out, ind + 2, pretty);
    } else {
        fputs("null", out);
    }

    if (pretty) {
        fputc('\n', out);
        put_indent(out, ind);
    }
    fputc('}', out);
}

static void print_fcall_json(const FunctionCall *f, FILE *out, int ind, bool pretty) {
    fputc('{', out);
    if (pretty)
        fputc('\n', out);

    if (pretty)
        put_indent(out, ind + 2);
    fputs("\"type\":\"Call\",", out);
    if (pretty)
        fputc('\n', out);

    /* callee: char *name; tulostetaan se Identifier-oliona.
       Jos Expression *callee; vaihda tähän sen tulostus. */
    if (pretty)
        put_indent(out, ind + 2);
    fputs("\"callee\":", out);
    if (f && f->name) {
        fputc('{', out);
        fputs("\"type\":\"Identifier\",\"name\":", out);
        print_esc_str(out, f->name);
        fputc('}', out);
    } else {
        fputs("null", out);
    }
    fputc(',', out);
    if (pretty)
        fputc('\n', out);

    if (pretty)
        put_indent(out, ind + 2);
    fputs("\"args\":", out);
    if (f)
        print_expr_array(out, &f->args, ind + 2, pretty);
    else
        fputs("[]", out);

    if (pretty) {
        fputc('\n', out);
        put_indent(out, ind);
    }
    fputc('}', out);
}

static void print_vardecl_json(const VariableDecl *v, FILE *out, int ind, bool pretty) {
    fputc('{', out);
    if (pretty)
        fputc('\n', out);

    if (pretty)
        put_indent(out, ind + 2);
    fputs("\"type\":\"VarDecl\",\"name\":", out);
    print_esc_str(out, v && v->name ? v->name : "(null)");

    if (v && v->initzr) {
        fputc(',', out);
        if (pretty)
            fputc('\n', out);
        if (pretty)
            put_indent(out, ind + 2);
        fputs("\"init\":", out);
        print_expr_json(v->initzr, out, ind + 2, pretty);
    }

    if (pretty) {
        fputc('\n', out);
        put_indent(out, ind);
    }
    fputc('}', out);
}

static void print_unit_json(const UnitExpression *e, FILE *out, int ind, bool pretty) {
    fputc('{', out);
    if (pretty)
        fputc('\n', out);

    if (pretty)
        put_indent(out, ind + 2);
    fputs("\"type\":\"Unit\"", out);
    // print_esc_str(out, e && v->name ? v->name : "(null)");

    // if (v && v->initzr) {
    //     fputc(',', out);
    //     if (pretty)
    //         fputc('\n', out);
    //     if (pretty)
    //         put_indent(out, ind + 2);
    //     fputs("\"init\":", out);
    //     print_expr_json(v->initzr, out, ind + 2, pretty);
    //}

    if (pretty) {
        fputc('\n', out);
        put_indent(out, ind);
    }
    fputc('}', out);
}

static void print_expr_json(const Expression *e, FILE *out, int ind, bool pretty) {
    if (!e) {
        fputs("null", out);
        return;
    }

    switch (e->kind) {
        case EXPR_LITERAL:
            fputc('{', out);
            fputs("\"type\":\"Literal\",\"value\":", out);
            if (e->as.lit) {
                switch (e->as.lit->kind) {
                    case LIT_INT:
                        fprintf(out, "%lld", (long long) e->as.lit->value.i);
                        break;
                    case LIT_BOOL:
                        fputs(e->as.lit->value.b ? "true" : "false", out);
                        break;
                    default:
                        fputs("null", out);
                        break;
                }
            } else
                fputs("null", out);
            fputc('}', out);
            break;

        case EXPR_IDENTIFIER:
            fputc('{', out);
            fputs("\"type\":\"Identifier\",\"name\":", out);
            print_esc_str(out, (e->as.ident && e->as.ident->name) ? e->as.ident->name : "(null)");
            fputc('}', out);
            break;

        case EXPR_UNARY:
            fputc('{', out);
            if (pretty)
                fputc('\n', out);
            if (pretty)
                put_indent(out, ind + 2);
            fputs("\"type\":\"Unary\",\"op\":", out);
            print_esc_str(out, e->as.unop && e->as.unop->op ? e->as.unop->op : "?");
            fputc(',', out);
            if (pretty)
                fputc('\n', out);
            if (pretty)
                put_indent(out, ind + 2);
            fputs("\"operand\":", out);
            print_expr_json(e->as.unop ? e->as.unop->operand : NULL, out, ind + 2, pretty);
            if (pretty) {
                fputc('\n', out);
                put_indent(out, ind);
            }
            fputc('}', out);
            break;

        case EXPR_BINARY:
            fputc('{', out);
            if (pretty)
                fputc('\n', out);
            if (pretty)
                put_indent(out, ind + 2);
            fputs("\"type\":\"Binary\",\"op\":", out);
            print_esc_str(out, e->as.binop && e->as.binop->op ? e->as.binop->op : "?");
            fputc(',', out);
            if (pretty)
                fputc('\n', out);
            if (pretty)
                put_indent(out, ind + 2);
            fputs("\"left\":", out);
            print_expr_json(e->as.binop ? e->as.binop->left : NULL, out, ind + 2, pretty);
            fputc(',', out);
            if (pretty)
                fputc('\n', out);
            if (pretty)
                put_indent(out, ind + 2);
            fputs("\"right\":", out);
            print_expr_json(e->as.binop ? e->as.binop->right : NULL, out, ind + 2, pretty);
            if (pretty) {
                fputc('\n', out);
                put_indent(out, ind);
            }
            fputc('}', out);
            break;

        case EXPR_IF:
            print_if_json(e->as.ifexpr, out, ind, pretty);
            break;

        case EXPR_WHILE:
            print_while_json(e->as.whileexpr, out, ind, pretty);
            break;

        case EXPR_FUNCTION_CALL:
            print_fcall_json(e->as.fcall, out, ind, pretty);
            break;

        case EXPR_VAR_DECL:
            print_vardecl_json(e->as.vardecl, out, ind, pretty);
            break;

        case EXPR_BLOCK:
            print_block_json(e->as.block, out, ind, pretty);
            break;
        case EXPR_UNIT:
            print_unit_json(e->as.uexpr, out, ind, pretty);
            break;

        default:
            fputs("{\"type\":\"Unknown\"}", out);
            break;
    }
}

void ast_print_json(const Expression *root, FILE *out, bool pretty) {
    print_expr_json(root, out, 0, pretty);
}
