#ifndef INTERPRETER_H
#define INTERPRETER_H
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include "ast.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    VAL_UNIT,
    VAL_INT,
    VAL_BOOL,
    VAL_FUNCTION
} ValueKind;

typedef enum {
    FN_PRINT_INT,
    FN_PRINT_BOOL,
    FN_READ_INT
} BuiltinFunction;

typedef struct Value {
    ValueKind kind;
    union {
        int64_t i;
        bool b;
        BuiltinFunction fn;
    } as;
} Value;

/*
 * Evaluates a program. Built-in functions read from 'in' and print to 'out'.
 * Returns true and stores the program's value in 'result' on success. On a
 * runtime error returns false and writes a message to 'err' (err_size bytes).
 */
bool interpret(const Expression *root, FILE *in, FILE *out, Value *result, char *err, size_t err_size);

#ifdef __cplusplus
}
#endif
#endif
