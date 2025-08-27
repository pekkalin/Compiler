#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "acutest.h"
#include "parser.h"
#include "ast.h"

extern int tokenize(const char *source, TokenArray *tokens);

// static void token_array_free(TokenArray *arr) {
//     if (!arr)
//         return;
//     for (size_t i = 0; i < arr->size; i++) {
//         free(arr->data[i].value);
//         arr->data[i].value = NULL;
//     }
//     free(arr->data);
//     arr->data = NULL;
//     arr->size = 0;
//     arr->capacity = 0;
// }

static int parse_ok(const char *src) {
    printf("Running tests\n");
    TokenArray tks = {0};
    int tokOk = tokenize(src, &tks);

    int rc = parse(&tks);

    token_array_free(&tks);

    return tokOk == 0 && rc == 0;
}

void test_literals_identifiers(void) {
    printf("Running..\n");
    TEST_CHECK(parse_ok("123"));
    TEST_CHECK(parse_ok("true"));
    TEST_CHECK(parse_ok("false"));
    TEST_CHECK(parse_ok("x"));
    TEST_CHECK(parse_ok("_x1"));
}

void test_unary_ops(void) {
    TEST_CHECK(parse_ok("-1-"));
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
    /* parserin pitäisi raportoida virhe mutta EI kaatua */
    TEST_CHECK(parse_ok("{ 1 2 }"));
}

void test_invalid_var_syntax(void) {
    TEST_CHECK(parse_ok("var = 3"));       // not implemented yet
    TEST_CHECK(parse_ok("var x: = 3"));    // not implemented yet
    TEST_CHECK(parse_ok("var x Int = 3")); // not implemented yet
}

void test_unbalanced_parens_braces(void) {
    TEST_CHECK(parse_ok("(1 + 2"));
    TEST_CHECK(parse_ok("{ 1; 2 "));
    TEST_CHECK(parse_ok("if true then { 1; "));
}

TEST_LIST = {{"literals_identifiers", test_literals_identifiers},
             {"unary_ops", test_unary_ops},
             //     {"binary_precedence_and_assoc", test_binary_precedence_and_assoc},
             //    {"parentheses_and_calls", test_parentheses_calls},
             //    {"blocks_and_semicolons", test_blocks_semicolons},
             //    {"var_decl_top_and_block", test_var_decl_top_and_block},
             //    {"if_while", test_if_while},
             //    {"mixed_program_examples", test_mixed_program_examples},

             /* Robustisuus: parseri ei saa kaatua virhesyötteillä */
             // {"invalid_missing_semicolon_in_block", test_invalid_missing_semicolon_in_block},
             // {"invalid_var_syntax", test_invalid_var_syntax},
             // {"unbalanced_parens_braces", test_unbalanced_parens_braces},

             {NULL, NULL}};
