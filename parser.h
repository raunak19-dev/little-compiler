#ifndef PARSER_H
#define PARSER_H

#include "lexer.h"

typedef enum {
    NODE_INT,
    NODE_UNARY,
    NODE_BINOP,
    NODE_RETURN,
    NODE_FUNC
} node_type;

typedef struct ast_node {
    node_type type;
    token_t *token;          // Operator ('+', '-'), number ('10'), or function name ('main')
    struct ast_node *left;   // Left operand for binary ops
    struct ast_node *right;  // Right operand for binary ops
    struct ast_node *body;   // Function body
    struct ast_node *expr;   // Return or unary operand
} ast_node_t;

ast_node_t *parser_parse(token_t *tokens);
void ast_print(ast_node_t *node);
void ast_free(ast_node_t *node);

#endif
