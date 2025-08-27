// tokenizer.h
#ifndef TOKENIZER_H
#define TOKENIZER_H
#include <stddef.h>
#include "token_types.h"

#ifdef __cplusplus
extern "C" {
#endif
struct ErrorArray;

#include <stdio.h>
#include <stdlib.h>
#include <ctype.h>
#include <math.h>

typedef struct Token {
    Loc loc;
    TokenType type;
    char *value;
} Token;

typedef struct TokenArray {
    Token *data;
    size_t size;
    size_t capacity;
} TokenArray;

int tokenize(const char *code, TokenArray *tokens, struct ErrorArray *errs);
const char *token_type_to_string(TokenType type);
void tokens_free(TokenArray *arr);

#ifdef __cplusplus
}
#endif
#endif
