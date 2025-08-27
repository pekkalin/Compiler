// parser.h
#ifndef PARSER_H
#define PARSER_H
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif
#include "tokenizer.h"
Token *peek(const TokenArray *tokens, size_t pos, size_t offset);
int parse(TokenArray *tokens);

#ifdef __cplusplus
}
#endif
#endif
