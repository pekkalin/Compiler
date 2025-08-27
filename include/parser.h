// parser.h
#ifndef PARSER_H
#define PARSER_H
#include <stddef.h>
#include "p_error.h"

#ifdef __cplusplus
extern "C" {
#endif
#include "tokenizer.h"

typedef struct Parser {
    TokenArray *tokens;
    size_t pos;
    ErrorArray *errs;
} Parser;

Token *peek(const TokenArray *tokens, size_t pos, size_t offset);
int parse(TokenArray *tokens, ErrorArray *errs);

#ifdef __cplusplus
}
#endif
#endif
