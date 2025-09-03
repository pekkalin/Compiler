#ifndef TOKEN_TYPES_H
#define TOKEN_TYPES_H

#ifdef __cplusplus
extern "C" {
#endif

typedef struct Loc {
    int ln, col;
} Loc;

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
    TOK_NOT,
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

#ifdef __cplusplus
}
#endif
#endif
