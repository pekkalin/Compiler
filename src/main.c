#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "ast_json.h"
#include "interpreter.h"
#include "p_error.h"
#include "p_memory.h"
#include "parser.h"
#include "tokenizer.h"
#include "type_checker.h"

// Reads a whole file as a string. Returns NULL and prints a message on failure.
static char *read_file(const char *path) {
    FILE *f = fopen(path, "rb");

    if (!f) {
        fprintf(stderr, "%s: %s\n", path, strerror(errno));
        return NULL;
    }

    size_t size = 0;
    size_t cap = 4096;
    char *buf = xmalloc(cap);
    size_t n;

    while ((n = fread(buf + size, 1, cap - size - 1, f)) > 0) {
        size += n;

        if (size == cap - 1) {
            cap *= 2;
            buf = xrealloc(buf, cap);
        }
    }

    const char *problem = ferror(f) ? strerror(errno) : NULL;
    fclose(f);
    buf[size] = '\0';

    if (!problem && strlen(buf) != size) {
        problem = "file contains a NUL byte";
    }

    if (problem) {
        fprintf(stderr, "%s: %s\n", path, problem);
        free(buf);
        return NULL;
    }

    return buf;
}

static void print_errors(const char *path, const ErrorArray *errs) {
    for (size_t i = 0; i < errs->size; i++) {
        const ParseError *e = &errs->data[i];
        fprintf(stderr, "%s:%d:%d: error: %s (got %s, expected %s)\n", path, e->loc.ln, e->loc.col, e->msg, e->got ? e->got : "?", e->expected ? e->expected : "?");
    }
}

int main(int argc, char **argv) {
    bool print_ast = argc == 3 && strcmp(argv[1], "--ast") == 0;

    if (argc != 2 && !print_ast) {
        fprintf(stderr, "usage: %s [--ast] FILE\n", argv[0]);
        return 2;
    }

    const char *path = argv[argc - 1];
    char *source = read_file(path);

    if (!source) {
        return 1;
    }

    TokenArray tokens = {0};
    ErrorArray errs = {0};

    if (tokenize(source, &tokens, &errs) != 0) {
        free(source);
        return 1;
    }

    Expression *root = parse(&tokens, &errs);
    bool ok = errs.size == 0;
    print_errors(path, &errs);

    if (print_ast) {
        ast_print_jsonln(root, true);
    } else if (ok) {
        Value result;
        TypeError type_err;
        RuntimeError err;

        if (!type_check(root, &type_err)) {
            ok = false;
            fprintf(stderr, "%s:%d:%d: type error: %s\n", path, type_err.loc.ln, type_err.loc.col, type_err.msg);
        } else if (!interpret(root, stdin, stdout, &result, &err)) {
            ok = false;
            fflush(stdout); // Keep the program's output before the error message
            fprintf(stderr, "%s:%d:%d: runtime error: %s\n", path, err.loc.ln, err.loc.col, err.msg);
        }
    }

    tokens_free(&tokens);
    errors_free(&errs);
    free(source);

    return ok ? 0 : 1;
}
