#include <string.h>
#include "acutest.h"
#include "parser.h"
#include "tokenizer.h"
#include "type_checker.h"

static bool check_source(const char *src, TypeError *err) {
    TokenArray tks = {0};
    ErrorArray errs = {0};
    TEST_ASSERT(tokenize(src, &tks, &errs) == 0);
    Expression *root = parse(&tks, &errs);
    TEST_ASSERT_(errs.size == 0, "syntax error in: %s", src);
    tokens_free(&tks);

    return type_check(root, err);
}

static void accepts(const char *src) {
    TypeError err = {0};
    TEST_CHECK_(check_source(src, &err), "%s", src);
    TEST_MSG("%d:%d: %s", err.loc.ln, err.loc.col, err.msg);
}

/* Rejected at the given column of line 1, with a message containing the given text */
static void rejects(const char *src, int col, const char *msg) {
    TypeError err = {0};
    bool ok = check_source(src, &err);
    TEST_CHECK_(!ok && err.loc.ln == 1 && err.loc.col == col && strstr(err.msg, msg), "%s", src);
    TEST_MSG("%d:%d: %s", err.loc.ln, err.loc.col, err.msg);
}

void test_operators(void) {
    accepts("-1 + 2 * 3 / 4 % 5 < 6");
    accepts("not true and 1 <= 2 or 3 >= 4 == (5 > 6)");
    accepts("1 == 2; true != false; {} == {}");
    rejects("-true", 2, "must be Int, got Bool");
    rejects("not 1", 5, "must be Bool, got Int");
    rejects("true + 1", 1, "operand of '+' must be Int");
    rejects("1 * {}", 5, "must be Int, got Unit");
    rejects("1 < true", 5, "operand of '<' must be Int");
    rejects("true and 1", 10, "operand of 'and' must be Bool");
    rejects("1 or true", 1, "operand of 'or' must be Bool");
    rejects("1 == true", 3, "same type, got Int and Bool");
    rejects("{} != 1", 4, "same type, got Unit and Int");
}

void test_variables(void) {
    accepts("var x = 1; x = x + 1; var b: Bool = x == 2; b = not b; var u: Unit = {}");
    accepts("var a = 1; var b = 2; a = b = 3");
    rejects("var x: Int = true", 14, "declared as Int, got Bool");
    rejects("var x: Bool = 1", 15, "declared as Bool, got Int");
    rejects("var x: Unit = 1", 15, "declared as Unit, got Int");
    rejects("var x = 1; x = true", 14, "same type, got Int and Bool");
    rejects("x", 1, "undefined variable 'x'");
    rejects("x = 1", 1, "undefined variable 'x'");
    rejects("var x = x", 9, "undefined variable 'x'");
    rejects("var x = var y = 1; x + 1", 20, "must be Int, got Unit");
}

void test_scopes(void) {
    accepts("var x = 1; { var x = true; not x }; x + 1");
    accepts("var x = 1; { var x = x == 1; not x }");
    rejects("var x = 1; var x = 2", 12, "already declared");
    rejects("{ var x = 1; } x", 16, "undefined variable 'x'");
    rejects("if true then var x = 1; x", 25, "undefined variable 'x'");
}

void test_control_flow(void) {
    accepts("(if true then 1 else 2) + 1");
    accepts("if true then 1; if true then {1;} else {}");
    accepts("var i = 0; while i < 3 do i = i + 1");
    accepts("{1; true} and {2; false}");
    rejects("if 1 then 2", 4, "condition of 'if' must be Bool");
    rejects("while {} do 2", 7, "condition of 'while' must be Bool");
    rejects("if true then 1 else {}", 22, "branches of 'if'");
    rejects("if true then 1 else {2;}", 24, "got Int and Unit");
    rejects("(if true then 1) + 1", 2, "must be Int, got Unit");
    rejects("1 + while false do 1", 5, "must be Int, got Unit");
    rejects("{1;} + 1", 1, "must be Int, got Unit");
    /* Code that is never run is checked too */
    rejects("if false then { 1 + true }", 21, "must be Int");
}

void test_functions(void) {
    accepts("print_int(read_int() + 1); print_bool(1 < 2)");
    accepts("var print_int = 1; print_int + 1");
    rejects("print_int(true)", 11, "must be Int, got Bool");
    rejects("print_bool(1)", 12, "must be Bool, got Int");
    rejects("print_int()", 1, "expects 1 argument");
    rejects("read_int(1)", 1, "expects 0 argument");
    rejects("print_int(1) + 1", 1, "must be Int, got Unit");
    rejects("foo()", 1, "undefined function 'foo'");
    rejects("var x = 1; x()", 12, "'x' is not a function");
    rejects("var p = print_int", 9, "can only be called");
    rejects("print_int = 1", 1, "can only be called");
}

void test_programs(void) {
    accepts("");
    accepts("var n: Int = read_int();\n"
            "print_int(n);\n"
            "while n > 1 do {\n"
            "  if n % 2 == 0 then { n = n / 2; } else { n = 3*n + 1; }\n"
            "  print_int(n);\n"
            "}\n");
}

TEST_LIST = {{"operators", test_operators},
             {"variables", test_variables},
             {"scopes", test_scopes},
             {"control_flow", test_control_flow},
             {"functions", test_functions},
             {"programs", test_programs},
             {NULL, NULL}};
