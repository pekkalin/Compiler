#include "tokenizer.h"
#include "parser.h"
#include <stdio.h>

int main(void) {

    // char* code = "var n: Int = read_int();\n print_int(n); while n > 1 do { if n % 2 == 0 then {
    // n = n / 2;} else { n = 3*n + 1; } print_int(n);}"; char* code = "var pekka = ";
    char *code = "1 + if a < b then 2";
    char *dowhile = "while n < 1 do {1 + 2; a > b;}";
    char *vardecl = "var s = 1 + if a < b then 2 else 3";
    char *func_call = "foo(x, y)";
    char *func_call2 = "foo(bar(x), a + b)";
    char *code5 = "if a < b then 2 else 3";
    char *multi = "var s = 1; while n < 1 do {1 + 2; a > b;}";

    char *full_code = "var n = read_int();print_int(n); while n > 1 do {if n % 2 == 0 then {n "
                      "= n / 2;}else {n = 3 * n + 1;}print_int(n);}";

    char *sdsds = "var n = read_int();print_int(n)";
    char *if_else_the = "if a < b then {b} else {d}";
    char *iffia = "if n % 2 > 0 then {var n = 1; var m = 3; var y = 8} else {n = 3 * n + 1;}";
    char *vari = "n = n / 2";
    char *ggg = "if n % 2 == 0 then {n = n / 2}";
    TokenArray token_arr = {0};
    tokenize(vardecl, &token_arr);

    // for(int i = 0; i < token_arr.size; i ++) {
    //     Token *t = &token_arr.data[i];
    //     printf("%s @(%d,%d): %s\n", t->name, t->loc.ln, t->loc.col, t->value);
    // }

    parse(&token_arr);

    return 0;
}