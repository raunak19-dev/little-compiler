#ifndef PARSER_H
#define PARSER_H

#include "lexer.h"

typedef enum {
    NODE_INT,
    NODE_VAR,
    NODE_UNARY,
    NODE_BINOP,
    NODE_VAR_DECL,
    NODE_ASSIGN,
    NODE_RETURN,
    NODE_FUNC
} node_type;

typedef struct ast_node {
    node_type type;
    token_t *token;          // Identifier, operator, number, or function name
    struct ast_node *left;   // Left operand for binary ops
    struct ast_node *right;  // Right operand for binary ops
    struct ast_node *body;   // First statement in function body
    struct ast_node *expr;   // Initializer, RHS, return, or unary operand
    struct ast_node *next;   // Next statement in a block
} ast_node_t;

ast_node_t *parser_parse(token_t *tokens);
void ast_print(ast_node_t *node);
void ast_free(ast_node_t *node);

#endif
