#include "tokenizer.h"
#include "p_memory.h"
#include <regex.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <p_error.h>

#define COUNT_OF(a) (sizeof(a) / sizeof((a)[0]))

struct Rule {
    TokenType type;
    char *pattern;
    regex_t re;
};

static struct Rule RULES[] = {{TOK_WHITESPACE, "^[ \t\r]+", {0}},
                              {TOK_NEWLINE, "^\n+", {0}},
                              {TOK_COMMENT, "^(//|#)[^\n]*", {0}},
                              {TOK_NOT, "^not", {0}},
                              {TOK_VAR, "^var", {0}},
                              {TOK_IF, "^if", {0}},
                              {TOK_ELSE, "^else", {0}},
                              {TOK_DO, "^do", {0}},
                              {TOK_WHILE, "^while", {0}},
                              {TOK_THEN, "^then", {0}},
                              {TOK_OR, "^or", {0}},
                              {TOK_AND, "^and", {0}},
                              {TOK_BOOL_LITERAL, "^(true|false)", {0}},
                              {TOK_TYPE, "^(Int|Bool|Unit)", {0}},
                              {TOK_INT_LITERAL, "^[0-9]+", {0}},
                              {TOK_PLUS, "^\\+", {0}},
                              {TOK_MINUS, "^-", {0}},
                              {TOK_STAR, "^\\*", {0}},
                              {TOK_SLASH, "^/", {0}},
                              {TOK_MOD, "^%", {0}},
                              {TOK_EQ, "^==", {0}},
                              {TOK_NEQ, "^!=", {0}},
                              {TOK_LTE, "^<=", {0}},
                              {TOK_GTE, "^>=", {0}},
                              {TOK_LT, "^<", {0}},
                              {TOK_GT, "^>", {0}},
                              {TOK_ASSIGN, "^=", {0}},
                              {TOK_LPAREN, "^\\(", {0}},
                              {TOK_RPAREN, "^\\)", {0}},
                              {TOK_LBRACE, "^\\{", {0}},
                              {TOK_RBRACE, "^\\}", {0}},
                              {TOK_LBRACKET, "^\\[", {0}},
                              {TOK_RBRACKET, "^\\]", {0}},
                              {TOK_SEMICOLON, "^;", {0}},
                              {TOK_COMMA, "^,", {0}},
                              {TOK_COLON, "^:", {0}},
                              {TOK_DOT, "^\\.", {0}},
                              {TOK_IDENTIFIER, "^[A-Za-z_][A-Za-z0-9_]*", {0}}};

static const size_t N_RULES = COUNT_OF(RULES);

const char *token_type_to_string(TokenType type) {
    switch (type) {
        case TOK_EOF: return "TOK_EOF";
        case TOK_WHITESPACE: return "TOK_WHITESPACE";
        case TOK_NEWLINE: return "TOK_NEWLINE";
        case TOK_COMMENT: return "TOK_COMMENT";
        case TOK_KEYWORD: return "TOK_KEYWORD";
        case TOK_BOOL_LITERAL: return "TOK_BOOL_LITERAL";
        case TOK_TYPE: return "TOK_TYPE";
        case TOK_INT_LITERAL: return "TOK_INT_LITERAL";
        case TOK_PLUS: return "TOK_PLUS";
        case TOK_MINUS: return "TOK_MINUS";
        case TOK_STAR: return "TOK_STAR";
        case TOK_SLASH: return "TOK_SLASH";
        case TOK_MOD: return "TOK_MOD";
        case TOK_ASSIGN: return "TOK_ASSIGN";
        case TOK_EQ: return "TOK_EQ";
        case TOK_NEQ: return "TOK_NEQ";
        case TOK_LTE: return "TOK_LTE";
        case TOK_GTE: return "TOK_GTE";
        case TOK_LT: return "TOK_LT";
        case TOK_GT: return "TOK_GT";
        case TOK_PUNCT: return "TOK_PUNCT";
        case TOK_IDENTIFIER: return "TOK_IDENTIFIER";
        case TOK_LPAREN: return "TOK_LPAREN";
        case TOK_RPAREN: return "TOK_RPAREN";
        case TOK_LBRACE: return "TOK_LBRACE";
        case TOK_RBRACE: return "TOK_RBRACE";
        case TOK_LBRACKET: return "TOK_LBRACKET";
        case TOK_RBRACKET: return "TOK_RBRACKET";
        case TOK_SEMICOLON: return "TOK_SEMICOLON";
        case TOK_COMMA: return "TOK_COMMA";
        case TOK_COLON: return "TOK_COLON";
        case TOK_DOT: return "TOK_DOT";
        case TOK_NOT: return "TOK_NOT";
        case TOK_VAR: return "TOK_VAR";
        case TOK_IF: return "TOK_IF";
        case TOK_ELSE: return "TOK_ELSE";
        case TOK_DO: return "TOK_DO";
        case TOK_WHILE: return "TOK_WHILE";
        case TOK_THEN: return "TOK_THEN";
        case TOK_OR: return "TOK_OR";
        case TOK_AND: return "TOK_AND";
        case TOK_UNKNOWN: return "TOK_UNKNOWN";
        default: return "UNKNOWN_TOKEN";
    }
}

static int token_array_push(TokenArray *arr, Token tok) {
    if (arr->size == arr->capacity) {
        size_t newcap = arr->capacity == 0 ? 8 : arr->capacity * 2;
        Token *newdata = realloc(arr->data, newcap * sizeof(Token));

        if (!newdata)
            return 1;

        arr->data = newdata;
        arr->capacity = newcap;
    }

    arr->data[arr->size++] = tok;

    return 0;
}

static int rules_init(void) {
    for (size_t i = 0; i < N_RULES; i++) {
        int rc = regcomp(&RULES[i].re, RULES[i].pattern, REG_EXTENDED);

        if (rc != 0) {
            char buf[256];
            regerror(rc, &RULES[i].re, buf, sizeof buf);
            fprintf(stderr, "regcomp failed for %d: %s\n", RULES[i].type, buf);

            return rc;
        }
    }

    return 0;
}

static void rules_free(void) {
    for (size_t i = 0; i < N_RULES; i++)
        regfree(&RULES[i].re);
}

static void token_free(Token *t) {
    free(t->value);
    t->value = NULL;
}

void tokens_free(TokenArray *arr) {
    for (size_t i = 0; i < arr->size; i++) {
        free(arr->data[i].value);
    }

    // free(arr->data);
}

static bool is_ident_char(char c) {
    return isalnum((unsigned char) c) || c == '_';
}

static void advance_loc(Loc *loc, const char *from, size_t len) {
    for (size_t i = 0; i < len; i++) {
        if (from[i] == '\n') {
            loc->ln++;
            loc->col = 1;
        } else {
            loc->col++;
        }
    }
}

int next_token(const char **p_inout, Loc *loc_inout, Token *out, ErrorArray *errs) {
    const char *p = *p_inout;
    Loc loc = *loc_inout;

    regmatch_t m;

    for (;;) {
        if (*p == '\0')
            return 1;

        int matched = 0;

        // No token spans lines, so match only up to the end of the line. Otherwise every
        // regexec call would scan the rest of the source.
        size_t span = *p == '\n' ? strspn(p, "\n") : strcspn(p, "\n");

        for (size_t i = 0; i < N_RULES; i++) {
            m.rm_so = 0;
            m.rm_eo = (regoff_t) span;

            if (regexec(&RULES[i].re, p, 1, &m, REG_STARTEND) == 0 && m.rm_so == 0) {
                int len = (int) (m.rm_eo - m.rm_so);

                // A keyword must not be a prefix of a longer identifier, e.g. "order" is not "or" + "der"
                if (isalpha((unsigned char) *p) && RULES[i].type != TOK_IDENTIFIER && is_ident_char(p[len])) {
                    continue;
                }

                if (RULES[i].type == TOK_WHITESPACE || RULES[i].type == TOK_NEWLINE || RULES[i].type == TOK_COMMENT) {
                    advance_loc(&loc, p, (size_t) len);
                    p += len;
                    matched = 1;
                    break;
                }

                out->loc = loc;
                out->type = RULES[i].type;
                out->value = xstrndup(p, (size_t) len);
                advance_loc(&loc, p, (size_t) len);
                p += len;

                *p_inout = p;
                *loc_inout = loc;
                return 0;
            }
        }

        if (!matched) {
            out->loc = loc;
            out->type = TOK_UNKNOWN;
            out->value = xstrndup(p, 1);
            push_error(errs, loc, "unknown character", out->value, "valid token", ERR_LEX);
            advance_loc(&loc, p, 1);
            p += 1;
            *p_inout = p;
            *loc_inout = loc;

            return 0;
        }
    }
}

static void token_array_reset(TokenArray *arr) {
    if (!arr) {
        return;
    }

    tokens_free(arr);
    *arr = (TokenArray) {0};
}

static void error_array_reset(ErrorArray *errs) {
    if (!errs) {
        return;
    }

    errors_free(errs);
    *errs = (ErrorArray) {0};
}

int tokenize(const char *code, TokenArray *tokens, ErrorArray *errs) {
    if (rules_init() != 0) {
        fprintf(stderr, "Error when initializing rules!");
        return 1;
    }

    token_array_reset(tokens);
    error_array_reset(errs);

    Token tok = {0};
    const char *p = code;
    Loc loc = {.ln = 1, .col = 1};

    while (next_token(&p, &loc, &tok, errs) != 1) {
        if (token_array_push(tokens, tok) != 0) {
            //  token_free(&tok);
            rules_free();
            return 1;
        }
    }

    size_t len = tok.value ? strlen(tok.value) : 1;
    Loc eof_loc = {.ln = tok.loc.ln, .col = tok.loc.col + (int) len};
    Token eof = {.loc = eof_loc, .type = TOK_EOF, .value = NULL};
    token_array_push(tokens, eof);
    // tokens_free(tokens);
    rules_free();

    return 0;
}
