#include "parser.h"
#include "ast.h"
#include "p_error.h"
#include "p_memory.h"
#include <stddef.h>
#include <stdbool.h>

bool p_sync(TokenType type, const TokenType *sync_types, size_t types_size) {
    for (size_t i = 0; i < types_size; i++) {
        if (type == sync_types[i]) {
            return true;
        }
    }

    return false;
}
void panic(const TokenArray *tokens, size_t *pos, const TokenType *sync_types, size_t types_size) {
    Token *tok;

    while ((tok = peek(tokens, *pos, 0)) != NULL) {
        // Never skip past EOF, callers rely on peek() returning a token
        if (tok->type == TOK_EOF || p_sync(tok->type, sync_types, types_size)) {
            break;
        }

        (*pos)++;
    }
}

void errors_init(ErrorArray *errs) {
    errs->data = NULL;
    errs->size = 0;
    errs->capacity = 0;
}

void push_error(ErrorArray *errs, Loc loc, const char *msg, const char *got, const char *expected, ErrorPhase phase) {
    if (errs->size == errs->capacity) {
        size_t newcap = errs->capacity == 0 ? 8 : errs->capacity * 2;
        errs->data = xrealloc(errs->data, newcap * sizeof(ParseError));
        errs->capacity = newcap;
    }

    ParseError *e = &errs->data[errs->size++];

    e->loc = loc;
    e->sev = SEV_ERROR;
    e->phase = phase;
    e->msg = xstrdup(msg);
    e->got = got ? xstrdup(got) : NULL;
    e->expected = expected ? xstrdup(expected) : NULL;
}

void errors_free(ErrorArray *errs) {
    if (errs == NULL) {
        return;
    }

    for (size_t i = 0; i < errs->size; i++) {
        free(errs->data[i].msg);
        free(errs->data[i].got);
        free(errs->data[i].expected);
    }

    free(errs->data);
    errs->data = NULL;
    errs->size = errs->capacity = 0;
}