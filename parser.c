#include "parser.h"
#include <stdio.h>
#include <stdlib.h>

static ast_node_t *node_create(node_type type, token_t *token) {
    ast_node_t *node = calloc(1, sizeof(ast_node_t));
    node->type = type;
    node->token = token;
    return node;
}

// Helper: Check karta hai ki current token wahi hai jo humein chahiye, aur pointer aage badhata hai
static token_t *expect(token_t **curr, token_type expected_type, const char *err_msg) {
    if (!curr || !*curr || (*curr)->type != expected_type) {
        fprintf(stderr, "Syntax Error: %s\n", err_msg);
        return NULL;
    }
    token_t *matched = *curr;
    *curr = (*curr)->next;
    return matched;
}

// Parse: return <number>;
static ast_node_t *parse_return(token_t **curr) {
    token_t *ret_tok = expect(curr, TOKEN_RETURN, "Expected 'return'");
    if (!ret_tok) return NULL;

    token_t *num_tok = expect(curr, TOKEN_INTEGER, "Expected integer after 'return'");
    if (!num_tok) return NULL;

    if (!expect(curr, TOKEN_SEMICOLON, "Expected ';' after return value")) return NULL;

    ast_node_t *ret_node = node_create(NODE_RETURN, ret_tok);
    ret_node->expr = node_create(NODE_INT, num_tok);
    return ret_node;
}

// Parse: i32 main() { return 0; }
ast_node_t *parser_parse(token_t *tokens) {
    if (!tokens || !tokens->next) return NULL;
    token_t *curr = tokens->next; // Dummy TOKEN_HEAD ko skip karein

    if (!expect(&curr, TOKEN_IDENTIFIER, "Expected return type (e.g., i32)")) return NULL;

    token_t *func_name = expect(&curr, TOKEN_IDENTIFIER, "Expected function name");
    if (!func_name) return NULL;

    if (!expect(&curr, TOKEN_LPAREN, "Expected '(' after function name")) return NULL;
    if (!expect(&curr, TOKEN_RPAREN, "Expected ')'")) return NULL;
    if (!expect(&curr, TOKEN_LCURLY, "Expected '{' to start function body")) return NULL;

    ast_node_t *body = parse_return(&curr);
    if (!body) return NULL;

    if (!expect(&curr, TOKEN_RCURLY, "Expected '}' at end of function")) return NULL;

    ast_node_t *func_node = node_create(NODE_FUNC, func_name);
    func_node->body = body;
    return func_node;
}

void ast_print(ast_node_t *node) {
    if (!node) return;
    if (node->type == NODE_FUNC) {
        printf("Function: %.*s()\n", (int)node->token->length, node->token->lexeme);
        ast_print(node->body);
    } else if (node->type == NODE_RETURN) {
        printf("  └── Return:\n");
        ast_print(node->expr);
    } else if (node->type == NODE_INT) {
        printf("        └── Int: %.*s\n", (int)node->token->length, node->token->lexeme);
    }
}

void ast_free(ast_node_t *node) {
    if (!node) return;
    ast_free(node->body);
    ast_free(node->expr);
    free(node);
}
