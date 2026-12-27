#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "acutest.h"
#include "parser.h"
#include "ast.h"
#include "tokenizer.h"
#include "ast_json.h"
#include "ast_visitor.h"

struct ErrorArray;

/* Parses the source. The AST owns its strings, so the tokens can be freed right away. */
static Expression *parse_src(const char *src, size_t *err_count) {
    TokenArray tks = {0};
    ErrorArray errs = {0};
    int rc = tokenize(src, &tks, &errs);
    TEST_ASSERT(rc == 0);

    Expression *expr = parse(&tks, &errs);
    *err_count = errs.size;
    errors_free(&errs);
    tokens_free(&tks);

    return expr;
}

/* Parsing succeeds without any errors */
static int parse_ok(const char *src) {
    size_t err_count = 0;
    Expression *expr = parse_src(src, &err_count);

    return expr != NULL && err_count == 0;
}

/* Parsing terminates cleanly and reports at least one error */
static int parse_fails(const char *src) {
    size_t err_count = 0;
    parse_src(src, &err_count);

    return err_count > 0;
}

static int is_binary(const Expression *e, const char *op) {
    return e != NULL && e->kind == EXPR_BINARY && strcmp(e->as.binop->op, op) == 0;
}

void test_literals_identifiers(void) {
    TEST_CHECK(parse_ok("123"));
    TEST_CHECK(parse_ok("true"));
    TEST_CHECK(parse_ok("false"));
    TEST_CHECK(parse_ok("x"));
    TEST_CHECK(parse_ok("_x1"));
}

void test_unary_ops(void) {
    TEST_CHECK(parse_ok("-1"));
    TEST_CHECK(parse_ok("not false"));
    TEST_CHECK(parse_ok("-(1)"));
    TEST_CHECK(parse_ok("not (true)"));
}

void test_binary_precedence_and_assoc(void) {
    /* Peruslausekkeet */
    TEST_CHECK(parse_ok("1 + 2 * 3 - 4"));
    TEST_CHECK(parse_ok("(1 + 2) * 3"));
    TEST_CHECK(parse_ok("1 * 2 + 3 * 4"));
    TEST_CHECK(parse_ok("1 < 2 and 3 < 4 or 5 == 5"));

    /* Assosiatiivisuus: = oikealle, muut vasemmalle */
    TEST_CHECK(parse_ok("a = b = 1"));
    TEST_CHECK(parse_ok("1 - 2 - 3"));
    TEST_CHECK(parse_ok("1 / 2 / 3"));
}

void test_binary_tree_shape(void) {
    size_t errs = 0;
    Expression *e = parse_src("1 + 2 * 3", &errs);
    TEST_ASSERT(errs == 0 && is_binary(e, "+"));
    TEST_CHECK(is_binary(e->as.binop->right, "*"));

    e = parse_src("1 - 2 - 3", &errs);
    TEST_ASSERT(errs == 0 && is_binary(e, "-"));
    TEST_CHECK(is_binary(e->as.binop->left, "-"));

    e = parse_src("a = b = 1", &errs);
    TEST_ASSERT(errs == 0 && is_binary(e, "="));
    TEST_CHECK(is_binary(e->as.binop->right, "="));

    e = parse_src("a or b and c", &errs);
    TEST_ASSERT(errs == 0 && is_binary(e, "or"));
    TEST_CHECK(is_binary(e->as.binop->right, "and"));

    e = parse_src("a and b or c", &errs);
    TEST_ASSERT(errs == 0 && is_binary(e, "or"));
    TEST_CHECK(is_binary(e->as.binop->left, "and"));
}

void test_var_decl_type(void) {
    size_t errs = 0;
    Expression *e = parse_src("var x: Int = 1 + 2", &errs);
    TEST_ASSERT(errs == 0 && e->kind == EXPR_VAR_DECL);
    TEST_CHECK(strcmp(e->as.vardecl->type_name, "Int") == 0);
    TEST_CHECK(is_binary(e->as.vardecl->initzr, "+"));

    e = parse_src("var x = 1", &errs);
    TEST_ASSERT(errs == 0 && e->kind == EXPR_VAR_DECL);
    TEST_CHECK(e->as.vardecl->type_name == NULL);
}

void test_parentheses_calls(void) {
    TEST_CHECK(parse_ok("(1)"));
    TEST_CHECK(parse_ok("foo()"));
    TEST_CHECK(parse_ok("foo(1)"));
    TEST_CHECK(parse_ok("foo(1, 2, 3)"));
    TEST_CHECK(parse_ok("foo(1+2, bar(3), 4*5)"));
}

void test_blocks_semicolons(void) {
    TEST_CHECK(parse_ok("{}"));
    TEST_CHECK(parse_ok("{ 1; }"));
    TEST_CHECK(parse_ok("{ 1; 2 }")); /* viimeinen ; valinnainen */
    TEST_CHECK(parse_ok("{ 1; 2; }"));
    TEST_CHECK(parse_ok("{ { 1; }; 2 }")); /* sisälohkot */
}

void test_var_decl_top_and_block(void) {
    TEST_CHECK(parse_ok("var x = 1; x"));
    TEST_CHECK(parse_ok("{ var x = 1; x }"));
    TEST_CHECK(parse_ok("var x: Int = 42; x"));
    TEST_CHECK(parse_ok("{ var b: Bool = true; b }"));
}

void test_if_while(void) {
    TEST_CHECK(parse_ok("if true then 1"));
    TEST_CHECK(parse_ok("if true then 1 else 2"));
    TEST_CHECK(parse_ok("while n > 1 do { n = n - 1; }"));
}

void test_mixed_program_examples(void) {
    const char *collatz = "var n: Int = read_int();\n"
                          "print_int(n);\n"
                          "while n > 1 do {\n"
                          "  if n % 2 == 0 then {\n"
                          "    n = n / 2;\n"
                          "  } else {\n"
                          "    n = 3*n + 1;\n"
                          "  }\n"
                          "  print_int(n);\n"
                          "}\n";
    TEST_CHECK(parse_ok(collatz));
}

void test_invalid_missing_semicolon_in_block(void) {
    TEST_CHECK(parse_ok("if a > b then {d; x; f }"));
    TEST_CHECK(parse_fails("if a > b then {d; x f }"));
}

void test_invalid_var_syntax(void) {
    TEST_CHECK(parse_fails("var = 3"));
    TEST_CHECK(parse_fails("var x: = 3"));
    TEST_CHECK(parse_fails("var x Int = 3"));
    TEST_CHECK(parse_fails("{ var = 3 }"));
    TEST_CHECK(parse_fails("{ var x: = 3; x }"));
}

void test_unbalanced_parens_braces(void) {
    TEST_CHECK(parse_fails("(1 + 2"));
    TEST_CHECK(parse_fails("{"));
    TEST_CHECK(parse_fails("{ 1; 2 "));
    TEST_CHECK(parse_fails("{ { 1 }"));
    TEST_CHECK(parse_fails("if true then { 1; "));
    TEST_CHECK(parse_fails("foo(1,)"));
    TEST_CHECK(parse_fails("foo(1"));
    TEST_CHECK(parse_fails("{ foo(1; 2 }"));
}

void test_int_range(void) {
    size_t errs = 0;
    Expression *e = parse_src("3000000000", &errs);
    TEST_CHECK(errs == 0 && e->as.lit->value.i == 3000000000LL);
    e = parse_src("9223372036854775807", &errs);
    TEST_CHECK(errs == 0 && e->as.lit->value.i == 9223372036854775807LL);
    TEST_CHECK(parse_fails("9223372036854775808"));
}

void test_keyword_prefixes(void) {
    const char *names[] = {"order", "android", "notx", "iffy", "double", "variable", "elsewhere", "trueish", "Integer", "do_it", "if1"};

    for (size_t i = 0; i < sizeof names / sizeof names[0]; i++) {
        size_t errs = 0;
        Expression *e = parse_src(names[i], &errs);
        TEST_CASE(names[i]);
        TEST_ASSERT(errs == 0 && e->kind == EXPR_IDENTIFIER);
        TEST_CHECK(strcmp(e->as.ident->name, names[i]) == 0);
    }

    TEST_CHECK(parse_ok("not(x)"));
}

/* The block has n expressions, and the last one is (or is not) unit */
static int block_shape(const char *src, size_t n, bool ends_in_unit) {
    size_t errs = 0;
    Expression *e = parse_src(src, &errs);

    if (errs != 0 || e->kind != EXPR_BLOCK || e->as.block->exprs.size != n) {
        return 0;
    }

    return (e->as.block->exprs.data[n - 1]->kind == EXPR_UNIT) == ends_in_unit;
}

void test_block_expressions(void) {
    size_t errs = 0;
    Expression *e = parse_src("x = {1}", &errs);
    TEST_ASSERT(errs == 0 && is_binary(e, "="));
    TEST_CHECK(e->as.binop->right->kind == EXPR_BLOCK);

    e = parse_src("{1} + 2", &errs);
    TEST_ASSERT(errs == 0 && is_binary(e, "+"));
    TEST_CHECK(e->as.binop->left->kind == EXPR_BLOCK);

    TEST_CHECK(parse_ok("foo({1})"));
    TEST_CHECK(block_shape("{}", 1, true));
    TEST_CHECK(block_shape("{ {1} }", 1, false));
    TEST_CHECK(block_shape("{ {1}; }", 2, true));
    TEST_CHECK(block_shape("{ {1} x; }", 3, true));
    TEST_CHECK(block_shape("{ if a then {1}; }", 2, true));
    TEST_CHECK(block_shape("{ if a then {1} b }", 2, false));
    TEST_CHECK(parse_fails("{ a {b} }"));
}

void test_assignment_target(void) {
    TEST_CHECK(parse_fails("1 = 2"));
    TEST_CHECK(parse_fails("a + b = 2"));
    TEST_CHECK(parse_fails("foo() = 2"));
}

void test_crlf(void) {
    TEST_CHECK(parse_ok("var x = 1;\r\n# comment\r\nx\r\n"));
}

static void count_identifiers(AstVisitor *v, const Expression *e) {
    if (e->kind == EXPR_IDENTIFIER) {
        (*(int *) v->userdata)++;
    }
}

void test_visitor_if_branches(void) {
    size_t errs = 0;
    int count = 0;
    AstVisitor v = {.userdata = &count, .pre = count_identifiers, .post = NULL};
    ast_walk_expr(&v, parse_src("if a then { b; c } else d", &errs));
    TEST_CHECK(errs == 0 && count == 4);
}

void test_error_node_json(void) {
    size_t errs = 0;
    char buf[64] = {0};
    FILE *f = tmpfile();
    TEST_ASSERT(f != NULL);
    ast_print_json(parse_src(")", &errs), f, false);
    rewind(f);
    TEST_CHECK(fgets(buf, sizeof buf, f) != NULL);
    fclose(f);
    TEST_CHECK(strcmp(buf, "{\"type\":\"Error\"}") == 0);
}

static int at(const Expression *e, int ln, int col) {
    return e != NULL && e->loc.ln == ln && e->loc.col == col;
}

void test_expression_locations(void) {
    size_t errs = 0;
    Expression *e = parse_src("var x = 1;\n{ foo(-x); }\nif x then 2\nelse while a do b;", &errs);
    TEST_ASSERT(errs == 0 && e->kind == EXPR_BLOCK && e->as.block->exprs.size == 4);
    Expression **top = e->as.block->exprs.data;
    TEST_CHECK(at(e, 1, 1));
    TEST_CHECK(at(top[0], 1, 1));
    TEST_CHECK(at(top[0]->as.vardecl->initzr, 1, 9));
    TEST_CHECK(at(top[1], 2, 1));
    TEST_CHECK(at(top[2], 3, 1));
    TEST_CHECK(at(top[2]->as.ifexpr->else_block->exprs.data[0], 4, 6));
    TEST_CHECK(top[3]->kind == EXPR_UNIT && top[3]->loc.ln == 4);

    Expression **inner = top[1]->as.block->exprs.data;
    TEST_CHECK(at(inner[0], 2, 3));
    TEST_CHECK(at(inner[0]->as.fcall->args.data[0], 2, 7));
    TEST_CHECK(at(inner[1], 2, 12)); /* implicit unit: the closing brace */

    e = parse_src("(a) + b", &errs);
    TEST_CHECK(errs == 0 && at(e, 1, 5) && at(e->as.binop->left, 1, 2) && at(e->as.binop->right, 1, 7));
}

TEST_LIST = {{"literals_identifiers", test_literals_identifiers},
             {"unary_ops", test_unary_ops},
             {"binary_precedence_and_assoc", test_binary_precedence_and_assoc},
             {"binary_tree_shape", test_binary_tree_shape},
             {"parentheses_and_calls", test_parentheses_calls},
             {"blocks_and_semicolons", test_blocks_semicolons},
             {"var_decl_top_and_block", test_var_decl_top_and_block},
             {"var_decl_type", test_var_decl_type},
             {"if_while", test_if_while},
             {"mixed_program_examples", test_mixed_program_examples},

             {"expression_locations", test_expression_locations},
             {"int_range", test_int_range},
             {"keyword_prefixes", test_keyword_prefixes},
             {"block_expressions", test_block_expressions},
             {"assignment_target", test_assignment_target},
             {"crlf", test_crlf},
             {"visitor_if_branches", test_visitor_if_branches},
             {"error_node_json", test_error_node_json},

             /* Robustisuus: parseri ei saa kaatua virhesyötteillä */
             {"invalid_missing_semicolon_in_block", test_invalid_missing_semicolon_in_block},
             {"invalid_var_syntax", test_invalid_var_syntax},
             {"unbalanced_parens_braces", test_unbalanced_parens_braces},

             {NULL, NULL}};
