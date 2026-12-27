#ifndef TYPE_CHECKER_H
#define TYPE_CHECKER_H
#include <stdbool.h>
#include "ast.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct TypeError {
    Loc loc;
    char msg[256];
} TypeError;

/*
 * Checks a program against the typing rules in SPECIFICATION.md. Returns true
 * if it is well-typed. Otherwise returns false and stores the first error in 'err'.
 */
bool type_check(const Expression *root, TypeError *err);

#ifdef __cplusplus
}
#endif
#endif
