#ifndef PARSER_H
#define PARSER_H

#include "lexer.h"

typedef enum {
    NODE_INT,
    NODE_STRING,
    NODE_VAR,
    NODE_UNARY,
    NODE_BINOP,
    NODE_VAR_DECL,
    NODE_ASSIGN,
    NODE_CALL,
    NODE_IF,
    NODE_WHILE,
    NODE_RETURN,
    NODE_FUNC
} node_type;

typedef struct ast_node {
    node_type type;
    token_t *token;             // Identifier, operator, literal, or keyword
    struct ast_node *left;      // Left operand for binary ops
    struct ast_node *right;     // Right operand for binary ops
    struct ast_node *body;      // Function body, if-then body, or while body
    struct ast_node *else_body; // Optional else / else-if branch for NODE_IF
    struct ast_node *expr;      // Condition, initializer, RHS, return, or unary operand
    struct ast_node *args;      // Linked list of call arguments (via ->next)
    struct ast_node *next;      // Next statement or next argument
} ast_node_t;

ast_node_t *parser_parse(token_t *tokens);
void ast_print(ast_node_t *node);
void ast_free(ast_node_t *node);

#endif
