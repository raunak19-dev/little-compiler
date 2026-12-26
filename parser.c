#include "parser.h"
#include <stdio.h>
#include <stdlib.h>

static ast_node_t *node_create(node_type type, token_t *token) {
    ast_node_t *node = calloc(1, sizeof(ast_node_t));
    if (!node) return NULL;
    node->type = type;
    node->token = token;
    return node;
}

static token_t *expect(token_t **curr, token_type expected_type, const char *err_msg) {
    if (!curr || !*curr || (*curr)->type != expected_type) {
        fprintf(stderr, "Syntax Error: %s\n", err_msg);
        return NULL;
    }
    token_t *matched = *curr;
    *curr = (*curr)->next;
    return matched;
}

static ast_node_t *parse_expr(token_t **curr);

// factor := INTEGER | '-' factor | '(' expr ')'
static ast_node_t *parse_factor(token_t **curr) {
    if (!curr || !*curr) {
        fprintf(stderr, "Syntax Error: Unexpected end of input in expression\n");
        return NULL;
    }

    if ((*curr)->type == TOKEN_INTEGER) {
        token_t *num_tok = *curr;
        *curr = (*curr)->next;
        return node_create(NODE_INT, num_tok);
    }

    if ((*curr)->type == TOKEN_MINUS) {
        token_t *op_tok = *curr;
        *curr = (*curr)->next;
        ast_node_t *operand = parse_factor(curr);
        if (!operand) return NULL;
        ast_node_t *node = node_create(NODE_UNARY, op_tok);
        node->expr = operand;
        return node;
    }

    if ((*curr)->type == TOKEN_LPAREN) {
        *curr = (*curr)->next;
        ast_node_t *inner = parse_expr(curr);
        if (!inner) return NULL;
        if (!expect(curr, TOKEN_RPAREN, "Expected ')' after expression")) {
            ast_free(inner);
            return NULL;
        }
        return inner;
    }

    fprintf(stderr, "Syntax Error: Expected integer, '-', or '('\n");
    return NULL;
}

// term := factor (('*' | '/') factor)*
static ast_node_t *parse_term(token_t **curr) {
    ast_node_t *left = parse_factor(curr);
    if (!left) return NULL;

    while (*curr && ((*curr)->type == TOKEN_STAR || (*curr)->type == TOKEN_SLASH)) {
        token_t *op_tok = *curr;
        *curr = (*curr)->next;
        ast_node_t *right = parse_factor(curr);
        if (!right) {
            ast_free(left);
            return NULL;
        }
        ast_node_t *bin = node_create(NODE_BINOP, op_tok);
        bin->left = left;
        bin->right = right;
        left = bin;
    }
    return left;
}

// expr := term (('+' | '-') term)*
static ast_node_t *parse_expr(token_t **curr) {
    ast_node_t *left = parse_term(curr);
    if (!left) return NULL;

    while (*curr && ((*curr)->type == TOKEN_PLUS || (*curr)->type == TOKEN_MINUS)) {
        token_t *op_tok = *curr;
        *curr = (*curr)->next;
        ast_node_t *right = parse_term(curr);
        if (!right) {
            ast_free(left);
            return NULL;
        }
        ast_node_t *bin = node_create(NODE_BINOP, op_tok);
        bin->left = left;
        bin->right = right;
        left = bin;
    }
    return left;
}

// Parse: return <expr>;
static ast_node_t *parse_return(token_t **curr) {
    token_t *ret_tok = expect(curr, TOKEN_RETURN, "Expected 'return'");
    if (!ret_tok) return NULL;

    ast_node_t *expr = parse_expr(curr);
    if (!expr) return NULL;

    if (!expect(curr, TOKEN_SEMICOLON, "Expected ';' after return expression")) {
        ast_free(expr);
        return NULL;
    }

    ast_node_t *ret_node = node_create(NODE_RETURN, ret_tok);
    ret_node->expr = expr;
    return ret_node;
}

// Parse: int main() { return <expr>; }
ast_node_t *parser_parse(token_t *tokens) {
    if (!tokens || !tokens->next) return NULL;
    token_t *curr = tokens->next; // Skip dummy TOKEN_HEAD

    if (!expect(&curr, TOKEN_IDENTIFIER, "Expected return type (e.g., int)")) return NULL;

    token_t *func_name = expect(&curr, TOKEN_IDENTIFIER, "Expected function name");
    if (!func_name) return NULL;

    if (!expect(&curr, TOKEN_LPAREN, "Expected '(' after function name")) return NULL;
    if (!expect(&curr, TOKEN_RPAREN, "Expected ')'")) return NULL;
    if (!expect(&curr, TOKEN_LCURLY, "Expected '{' to start function body")) return NULL;

    ast_node_t *body = parse_return(&curr);
    if (!body) return NULL;

    if (!expect(&curr, TOKEN_RCURLY, "Expected '}' at end of function")) {
        ast_free(body);
        return NULL;
    }

    ast_node_t *func_node = node_create(NODE_FUNC, func_name);
    func_node->body = body;
    return func_node;
}

static void ast_print_indent(ast_node_t *node, int depth) {
    if (!node) return;
    for (int i = 0; i < depth; i++) printf("  ");

    if (node->type == NODE_FUNC) {
        printf("Function: %.*s()\n", (int)node->token->length, node->token->lexeme);
        ast_print_indent(node->body, depth + 1);
    } else if (node->type == NODE_RETURN) {
        printf("Return:\n");
        ast_print_indent(node->expr, depth + 1);
    } else if (node->type == NODE_BINOP) {
        printf("BinOp: %.*s\n", (int)node->token->length, node->token->lexeme);
        ast_print_indent(node->left, depth + 1);
        ast_print_indent(node->right, depth + 1);
    } else if (node->type == NODE_UNARY) {
        printf("Unary: %.*s\n", (int)node->token->length, node->token->lexeme);
        ast_print_indent(node->expr, depth + 1);
    } else if (node->type == NODE_INT) {
        printf("Int: %.*s\n", (int)node->token->length, node->token->lexeme);
    }
}

void ast_print(ast_node_t *node) {
    ast_print_indent(node, 0);
}

void ast_free(ast_node_t *node) {
    if (!node) return;
    ast_free(node->left);
    ast_free(node->right);
    ast_free(node->body);
    ast_free(node->expr);
    free(node);
}
