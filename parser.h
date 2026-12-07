#ifndef PARSER_H
#define PARSER_H

#include "lexer.h"

typedef enum {
    NODE_INT,
    NODE_RETURN,
    NODE_FUNC
} node_type;

typedef struct ast_node {
    node_type type;
    token_t *token;          // Jaise '0' ya 'main' ka token
    struct ast_node *body;   // Function ke andar ka statement (return)
    struct ast_node *expr;   // Return ke aage ki value (0)
} ast_node_t;

ast_node_t *parser_parse(token_t *tokens);
void ast_print(ast_node_t *node);
void ast_free(ast_node_t *node);

#endif
