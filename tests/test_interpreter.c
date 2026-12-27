#include <stdio.h>
#include <string.h>
#include "acutest.h"
#include "interpreter.h"
#include "parser.h"
#include "tokenizer.h"

static char output[1024];
static RuntimeError error;

/* Runs a program with the given input. Leaves its output in 'output' and any error in 'error'. */
static bool run(const char *src, const char *input, Value *result) {
    TokenArray tks = {0};
    ErrorArray errs = {0};
    TEST_ASSERT(tokenize(src, &tks, &errs) == 0);
    Expression *root = parse(&tks, &errs);
    TEST_ASSERT_(errs.size == 0, "syntax error in: %s", src);
    tokens_free(&tks);

    FILE *in = tmpfile();
    FILE *out = tmpfile();
    TEST_ASSERT(in != NULL && out != NULL);
    fputs(input, in);
    rewind(in);
    error = (RuntimeError) {0};
    bool ok = interpret(root, in, out, result, &error);
    rewind(out);
    output[fread(output, 1, sizeof output - 1, out)] = '\0';
    fclose(in);
    fclose(out);

    return ok;
}

static void check_int(const char *src, int64_t expected) {
    Value v;
    bool ok = run(src, "", &v);
    TEST_CHECK_(ok && v.kind == VAL_INT && v.as.i == expected, "%s", src);
    TEST_MSG("error: %s", error.msg);
}

static void check_bool(const char *src, bool expected) {
    Value v;
    bool ok = run(src, "", &v);
    TEST_CHECK_(ok && v.kind == VAL_BOOL && v.as.b == expected, "%s", src);
    TEST_MSG("error: %s", error.msg);
}

static void check_unit(const char *src) {
    Value v;
    bool ok = run(src, "", &v);
    TEST_CHECK_(ok && v.kind == VAL_UNIT, "%s", src);
    TEST_MSG("error: %s", error.msg);
}

static void check_output(const char *src, const char *input, const char *expected) {
    Value v;
    bool ok = run(src, input, &v);
    TEST_CHECK_(ok && strcmp(output, expected) == 0, "%s", src);
    TEST_MSG("output: %s, error: %s", output, error.msg);
}

/* A runtime error whose message contains the given text */
static void check_error(const char *src, const char *input, const char *expected) {
    Value v;
    bool ok = run(src, input, &v);
    TEST_CHECK_(!ok && strstr(error.msg, expected) != NULL, "%s", src);
    TEST_MSG("error: %s", error.msg);
}

void test_arithmetic(void) {
    check_int("1 + 2 * 3 - 4", 3);
    check_int("(1 + 2) * 3", 9);
    check_int("10 - 3 - 2", 5);
    check_int("-7 / 2", -3);
    check_int("-7 % 2", -1);
    check_int("- - 5", 5);
    check_int("9223372036854775807", INT64_MAX);
    check_int("(-9223372036854775807 - 1) % -1", 0);
}

void test_comparison_and_logic(void) {
    check_bool("1 < 2", true);
    check_bool("2 <= 1", false);
    check_bool("2 > 1", true);
    check_bool("1 >= 1", true);
    check_bool("1 != 2", true);
    check_bool("true == false", false);
    check_bool("{} == {}", true);
    check_bool("not true or true", true);
    check_bool("true or true and false", true);
}

void test_short_circuit(void) {
    check_bool("var x = 1; false and {x = 2; true}; x == 1", true);
    check_bool("var x = 1; true or {x = 2; true}; x == 1", true);
    check_bool("var x = 1; true and {x = 2; true}; x == 2", true);
    check_bool("var x = 1; false or {x = 2; true}; x == 2", true);
}

void test_blocks_and_scopes(void) {
    check_int("{ 1; 2 }", 2);
    check_unit("{ 1; 2; }");
    check_unit("{}");
    check_unit("");
    check_int("var x = 1; { var x = 2; x = 3; } x", 1);
    check_int("var x = 1; { x = 2; } x", 2);
    check_int("var x = 1; { var x = x + 1; x }", 2);
    check_error("{ var x = 1; } x", "", "undefined variable 'x'");
    check_error("var x = 1; var x = 2", "", "already declared");
}

void test_assignment(void) {
    check_int("var a = 1; var b = 2; a = b = 5; a + b", 10);
    check_int("var a = 1; a = 7", 7);
    check_unit("var a = 1");
    check_error("a = 1", "", "undefined variable 'a'");
}

void test_if_and_while(void) {
    check_int("if true then 1 else 2", 1);
    check_int("if false then 1 else 2", 2);
    check_unit("if true then 1");
    check_unit("if false then 1");
    check_int("var i = 0; var s = 0; while i < 5 do { i = i + 1; s = s + i; } s", 15);
    check_int("var i = 0; while i < 3 do { var j = i; i = j + 1 } i", 3);
    check_unit("while false do 1");
}

void test_builtins(void) {
    check_output("print_int(-5); print_bool(true); print_bool(1 > 2)", "", "-5\ntrue\nfalse\n");
    check_output("print_int(read_int() - read_int())", " 10 \r\n-3\n", "13\n");
    check_output("var p = print_int; p(1)", "", "1\n");
    check_unit("print_int(1)");
    check_error("read_int()", "", "end of input");
    check_error("read_int()", "12abc\n", "not a 64-bit integer");
    check_error("read_int()", "\n", "not a 64-bit integer");
    check_error("read_int()", "9223372036854775808\n", "not a 64-bit integer");
    check_error("print_int()", "", "expects 1 argument");
    check_error("print_int(true)", "", "must be Int");
    check_error("foo()", "", "undefined function 'foo'");
    check_error("var x = 1; x()", "", "not a function");
}

void test_runtime_errors(void) {
    check_error("1 / 0", "", "division by zero");
    check_error("1 % 0", "", "division by zero");
    check_error("9223372036854775807 + 1", "", "overflow");
    check_error("(-9223372036854775807 - 1) / -1", "", "overflow");
    check_error("-(-9223372036854775807 - 1)", "", "overflow");
    check_error("1 + true", "", "must be Int");
    check_error("1 == true", "", "cannot compare");
    check_error("-true", "", "must be Int");
    check_error("not 1", "", "must be Bool");
    check_error("1 and true", "", "must be Bool");
    check_error("if 1 then 2", "", "must be Bool");
    check_error("while 1 do 2", "", "must be Bool");
    /* Execution stops at the error */
    check_error("print_int(1); 1 / 0; print_int(2)", "", "division by zero");
    TEST_CHECK(strcmp(output, "1\n") == 0);
}

static void check_error_at(const char *src, int ln, int col) {
    Value v;
    bool ok = run(src, "", &v);
    TEST_CHECK_(!ok && error.loc.ln == ln && error.loc.col == col, "%s", src);
    TEST_MSG("error: %d:%d: %s", error.loc.ln, error.loc.col, error.msg);
}

void test_error_locations(void) {
    /* Binary expressions are located at the operator */
    check_error_at("var a = 1;\n\n  a + 10 / 0", 3, 10);
    check_error_at("1 + true", 1, 3);
    check_error_at("1 ==\n true", 1, 3);
    check_error_at("1 +\n  x", 2, 3);
    check_error_at("var a = 1;\nb = a", 2, 1);
    check_error_at("var a = 1;\n{};\nvar a = 2", 3, 1);
    /* Operands and conditions are located at the offending expression */
    check_error_at("true and 1", 1, 10);
    check_error_at("not 1", 1, 5);
    check_error_at("-true", 1, 2);
    check_error_at("2 * -(-9223372036854775807 - 1)", 1, 5);
    check_error_at("if\n 1 then 2", 2, 2);
    check_error_at("while {1;} do 2", 1, 7);
    /* Calls */
    check_error_at("1;\n print_int(true)", 2, 12);
    check_error_at("1;\n print_int()", 2, 2);
    check_error_at("1;\n foo(1)", 2, 2);
    check_error_at("print_int(read_int())", 1, 11);
    /* Inside a loop and a branch */
    check_error_at("var i = 1;\r\nwhile true do {\r\n  if i == 1 then { 1 / 0 }\r\n}", 3, 22);
}

TEST_LIST = {{"arithmetic", test_arithmetic},
             {"comparison_and_logic", test_comparison_and_logic},
             {"short_circuit", test_short_circuit},
             {"blocks_and_scopes", test_blocks_and_scopes},
             {"assignment", test_assignment},
             {"if_and_while", test_if_and_while},
             {"builtins", test_builtins},
             {"runtime_errors", test_runtime_errors},
             {"error_locations", test_error_locations},
             {NULL, NULL}};
