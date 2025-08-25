// parser.h
#ifndef PARSER_H
#define PARSER_H
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif
#include "tokenizer.h"

int parse(TokenArray* tokens);

#ifdef __cplusplus
}
#endif
#endif
