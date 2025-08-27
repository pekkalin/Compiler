#include "tokenizer.h"
#include "parser.h"
#include <stdio.h>

int main(void) {
    char *invalidunary = "-1-";
    TokenArray token_arr = {0};
    tokenize(invalidunary, &token_arr);
    parse(&token_arr);

    return 0;
}
