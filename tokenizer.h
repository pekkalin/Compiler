// tokenizer.h
#ifndef TOKENIZER_H
#define TOKENIZER_H
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

#include <stdio.h>
#include <stdlib.h>
#include <ctype.h>
#include <math.h> // pow-funktiota varten

typedef enum {
    TOK_EOF,
    TOK_WHITESPACE,
    TOK_NEWLINE,
    TOK_COMMENT,
    TOK_KEYWORD,
    TOK_BOOL_LITERAL,
    TOK_TYPE,
    TOK_INT_LITERAL,
    TOK_PLUS,
    TOK_MINUS,
    TOK_STAR,
    TOK_SLASH,
    TOK_MOD,
    TOK_ASSIGN,
    TOK_EQ,
    TOK_NEQ,
    TOK_LTE,
    TOK_GTE,
    TOK_LT,
    TOK_GT,
    TOK_PUNCT,
    TOK_IDENTIFIER,
    TOK_LPAREN,
    TOK_RPAREN,
    TOK_LBRACE,
    TOK_RBRACE,
    TOK_LBRACKET,
    TOK_RBRACKET,
    TOK_SEMICOLON,
    TOK_COMMA,
    TOK_COLON,
    TOK_DOT,
    TOK_VAR,
    TOK_IF,
    TOK_ELSE,
    TOK_DO,
    TOK_WHILE,
    TOK_THEN,
    TOK_OR,
    TOK_AND,
    TOK_UNKNOWN
} TokenType;

typedef struct {
    int ln, col;
} Loc;

typedef struct {
    Loc loc;
    TokenType type;
    char *name;
    char *value;
} Token;

typedef struct {
    Token *data;
    size_t size;
    size_t capacity;
} TokenArray;

// Palauttaa 0 = OK, !=0 = virhe
int tokenize(const char *code, TokenArray *out_tokens);

// Vapauttaa tokenien value:t ja taulukon
void token_array_free(TokenArray *arr);

#ifdef __cplusplus
}
#endif
#endif
