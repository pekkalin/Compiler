#include "p_memory.h"
#include <stdlib.h>
#include <stdio.h>
#include <string.h>

void *xmalloc(size_t size) {
    void *p = malloc(size);

    if (!p) {
        fprintf(stderr, "fatal: out of memory (malloc %zu bytes)\n", size);
        exit(EXIT_FAILURE);
    }

    return p;
}

void *xcalloc(size_t nmemb, size_t size) {
    void *p = calloc(nmemb, size);

    if (!p) {
        fprintf(stderr, "fatal: out of memory (calloc %zu * %zu)\n", nmemb, size);
        exit(EXIT_FAILURE);
    }

    return p;
}

void *xrealloc(void *ptr, size_t size) {
    void *p = realloc(ptr, size);

    if (!p) {
        fprintf(stderr, "fatal: out of memory (realloc %zu bytes)\n", size);
        exit(EXIT_FAILURE);
    }

    return p;
}

char *xstrdup(const char *s) {
    char *p = strdup(s);

    if (!p) {
        fprintf(stderr, "fatal: out of memory (strdup)\n");
        exit(EXIT_FAILURE);
    }

    return p;
}

char *xstrndup(const char *s, size_t n) {
    char *p = strndup(s, n);

    if (!p) {
        fprintf(stderr, "fatal: out of memory (strndup)\n");
        exit(EXIT_FAILURE);
    }

    return p;
}
