#ifndef P_ERROR_H
#define P_ERROR_H
#include <stddef.h>
#include <stdbool.h>
#include "tokenizer.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    SEV_ERROR = 1,
    SEV_WARNING = 2
} ErrorSeverity;

typedef enum {
    ERR_LEX = 1,
    ERR_PARSE = 2
} ErrorPhase;

typedef struct ParseError {
    Loc loc;
    ErrorSeverity sev;
    ErrorPhase phase;
    char *msg;
    char *got;
    char *expected;
} ParseError;

typedef struct {
    ParseError *data;
    size_t size;
    size_t capacity;
} ErrorArray;

void errors_init(ErrorArray *errs);
void push_error(ErrorArray *errs, Loc loc, const char *msg, const char *got, const char *expected);
void errors_free(ErrorArray *errs);
bool sync(TokenType type, TokenType *sync_types, size_t types_size);
void panic(const TokenArray *tokens, size_t *pos, const TokenType *sync_types, size_t types_size);

#ifdef __cplusplus
}
#endif
#endif
