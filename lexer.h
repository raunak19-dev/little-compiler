#ifndef LEXER_H
#define LEXER_H

#include <stddef.h>
#include <stdint.h>

typedef enum {
    TOKEN_IDENTIFIER,
    TOKEN_STRING,
    TOKEN_INTEGER,
    TOKEN_FLOAT,
    TOKEN_CHAR,

    TOKEN_TRUE,
    TOKEN_FALSE,

    TOKEN_IF,
    TOKEN_ELSE,
    TOKEN_WHILE,
    TOKEN_FOR,
    TOKEN_BREAK,
    TOKEN_CASE,
    TOKEN_CONST,
    TOKEN_DO,
    TOKEN_ENUM,
    TOKEN_EXTERN,
    TOKEN_GOTO,
    TOKEN_INLINE,
    TOKEN_RETURN,
    TOKEN_SIGNED,
    TOKEN_UNSIGNED,
    TOKEN_STATIC,
    TOKEN_STRUCT,
    TOKEN_SWITCH,
    TOKEN_TYPEDEF,
    TOKEN_UNION,
    TOKEN_VOLATILE,

    TOKEN_COLON,
    TOKEN_SEMICOLON,
    TOKEN_COMMA,
    TOKEN_DOT,
    TOKEN_ASSIGN,
    TOKEN_ARROW,
    TOKEN_EQUAL,
    TOKEN_DEQUAL,
    TOKEN_GREATER,
    TOKEN_LSHIFT,
    TOKEN_RSHIFT,
     TOKEN_LSHIFT_EQ,
    TOKEN_RSHIFT_EQ,
    TOKEN_OR,
    TOKEN_BOR,
    TOKEN_BOR_EQ,
    TOKEN_OR_EQ,
    TOKEN_XOR,
    TOKEN_XOR_EQ,
    TOKEN_NOT,
    TOKEN_NOT_EQ,
    TOKEN_GREATER_EQ,
    TOKEN_LESS_EQ,
    TOKEN_LESS,
    TOKEN_LPAREN,
    TOKEN_RPAREN,
    TOKEN_LSQUARE,
    TOKEN_RSQUARE,
    TOKEN_LCURLY,
    TOKEN_RCURLY,
    TOKEN_PLUS_PLUS,
    TOKEN_MINUS_MINUS,
    TOKEN_MINUS,
    TOKEN_STAR,
    TOKEN_SLASH,
    TOKEN_HEAD,
    TOKEN_PLUS,
    TOKEN_PLUS_EQ,
    TOKEN_MINUS_EQ,
    TOKEN_STAR_EQ,
    TOKEN_SLASH_EQ,
    TOKEN_REF,

} token_type;

typedef struct token {
    char *lexeme;
    size_t length;
    token_type type;

    struct token *next;
    struct token *prev;
} token_t;

token_t *lexer_parse(char *src);

#endif
