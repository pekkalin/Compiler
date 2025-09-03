// parser.h
#ifndef PARSER_H
#define PARSER_H
#include <stddef.h>
#include "p_error.h"
#include "ast.h"

#ifdef __cplusplus
extern "C" {
#endif
#include "tokenizer.h"

typedef struct Parser {
    TokenArray *tokens;
    size_t pos;
    ErrorArray *errs;
} Parser;

Token *peek(const TokenArray *tokens, size_t pos, int offset);
Expression *parse(TokenArray *tokens, ErrorArray *errs);

#ifdef __cplusplus
}
#endif
#endif
