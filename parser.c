#include "parser.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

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

static int is_int_type(token_t *tok) {
    return tok && tok->type == TOKEN_IDENTIFIER &&
           tok->length == 3 && strncmp(tok->lexeme, "int", 3) == 0;
}

static ast_node_t *parse_expr(token_t **curr);
static ast_node_t *parse_stmt(token_t **curr);

// factor := INTEGER | STRING | IDENTIFIER | '-' factor | '(' expr ')'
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

    if ((*curr)->type == TOKEN_STRING) {
        token_t *str_tok = *curr;
        *curr = (*curr)->next;
        return node_create(NODE_STRING, str_tok);
    }

    if ((*curr)->type == TOKEN_IDENTIFIER) {
        token_t *var_tok = *curr;
        *curr = (*curr)->next;
        return node_create(NODE_VAR, var_tok);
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

    fprintf(stderr, "Syntax Error: Expected integer, string, variable, '-', or '('\n");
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

// additive := term (('+' | '-') term)*
static ast_node_t *parse_additive(token_t **curr) {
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

// relational := additive (('<' | '<=' | '>' | '>=') additive)*
static ast_node_t *parse_relational(token_t **curr) {
    ast_node_t *left = parse_additive(curr);
    if (!left) return NULL;

    while (*curr && ((*curr)->type == TOKEN_LESS || (*curr)->type == TOKEN_LESS_EQ ||
                     (*curr)->type == TOKEN_GREATER || (*curr)->type == TOKEN_GREATER_EQ)) {
        token_t *op_tok = *curr;
        *curr = (*curr)->next;
        ast_node_t *right = parse_additive(curr);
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

// equality := relational (('==' | '!=') relational)*
static ast_node_t *parse_equality(token_t **curr) {
    ast_node_t *left = parse_relational(curr);
    if (!left) return NULL;

    while (*curr && ((*curr)->type == TOKEN_EQUAL || (*curr)->type == TOKEN_NOT_EQ)) {
        token_t *op_tok = *curr;
        *curr = (*curr)->next;
        ast_node_t *right = parse_relational(curr);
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

static ast_node_t *parse_expr(token_t **curr) {
    return parse_equality(curr);
}

// block := '{' stmt* '}'
static ast_node_t *parse_block(token_t **curr, int *ok) {
    *ok = 0;
    if (!expect(curr, TOKEN_LCURLY, "Expected '{' to start block")) return NULL;

    ast_node_t *head = NULL;
    ast_node_t *tail = NULL;

    while (*curr && (*curr)->type != TOKEN_RCURLY) {
        ast_node_t *stmt = parse_stmt(curr);
        if (!stmt) {
            ast_free(head);
            return NULL;
        }
        if (!head) {
            head = stmt;
            tail = stmt;
        } else {
            tail->next = stmt;
            tail = stmt;
        }
    }

    if (!expect(curr, TOKEN_RCURLY, "Expected '}' at end of block")) {
        ast_free(head);
        return NULL;
    }

    *ok = 1;
    return head;
}

// Parse: if '(' expr ')' '{' stmt* '}' (else (if_stmt | '{' stmt* '}'))?
static ast_node_t *parse_if(token_t **curr) {
    token_t *if_tok = expect(curr, TOKEN_IF, "Expected 'if'");
    if (!if_tok) return NULL;

    if (!expect(curr, TOKEN_LPAREN, "Expected '(' after 'if'")) return NULL;
    ast_node_t *cond = parse_expr(curr);
    if (!cond) return NULL;
    if (!expect(curr, TOKEN_RPAREN, "Expected ')' after if condition")) {
        ast_free(cond);
        return NULL;
    }

    int ok = 0;
    ast_node_t *then_body = parse_block(curr, &ok);
    if (!ok) {
        ast_free(cond);
        return NULL;
    }

    ast_node_t *else_body = NULL;
    if (*curr && (*curr)->type == TOKEN_ELSE) {
        *curr = (*curr)->next; // consume 'else'
        if (*curr && (*curr)->type == TOKEN_IF) {
            else_body = parse_if(curr);
            if (!else_body) {
                ast_free(cond);
                ast_free(then_body);
                return NULL;
            }
        } else {
            int else_ok = 0;
            else_body = parse_block(curr, &else_ok);
            if (!else_ok) {
                ast_free(cond);
                ast_free(then_body);
                return NULL;
            }
        }
    }

    ast_node_t *if_node = node_create(NODE_IF, if_tok);
    if_node->expr = cond;
    if_node->body = then_body;
    if_node->else_body = else_body;
    return if_node;
}

// Parse: while '(' expr ')' '{' stmt* '}'
static ast_node_t *parse_while(token_t **curr) {
    token_t *while_tok = expect(curr, TOKEN_WHILE, "Expected 'while'");
    if (!while_tok) return NULL;

    if (!expect(curr, TOKEN_LPAREN, "Expected '(' after 'while'")) return NULL;
    ast_node_t *cond = parse_expr(curr);
    if (!cond) return NULL;
    if (!expect(curr, TOKEN_RPAREN, "Expected ')' after while condition")) {
        ast_free(cond);
        return NULL;
    }

    int ok = 0;
    ast_node_t *body = parse_block(curr, &ok);
    if (!ok) {
        ast_free(cond);
        return NULL;
    }

    ast_node_t *while_node = node_create(NODE_WHILE, while_tok);
    while_node->expr = cond;
    while_node->body = body;
    return while_node;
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

// Parse: int <ident> (= <expr>)?;
static ast_node_t *parse_var_decl(token_t **curr) {
    *curr = (*curr)->next; // consume 'int'

    token_t *name_tok = expect(curr, TOKEN_IDENTIFIER, "Expected variable name after 'int'");
    if (!name_tok) return NULL;

    ast_node_t *init = NULL;
    if (*curr && (*curr)->type == TOKEN_ASSIGN) {
        *curr = (*curr)->next; // consume '='
        init = parse_expr(curr);
        if (!init) return NULL;
    }

    if (!expect(curr, TOKEN_SEMICOLON, "Expected ';' after variable declaration")) {
        ast_free(init);
        return NULL;
    }

    ast_node_t *decl = node_create(NODE_VAR_DECL, name_tok);
    decl->expr = init;
    return decl;
}

// Parse: <ident> '(' (expr (',' expr)*)? ')' ';'
static ast_node_t *parse_call(token_t **curr) {
    token_t *name_tok = expect(curr, TOKEN_IDENTIFIER, "Expected function name");
    if (!name_tok) return NULL;

    if (!expect(curr, TOKEN_LPAREN, "Expected '(' after function name")) return NULL;

    ast_node_t *args_head = NULL;
    ast_node_t *args_tail = NULL;

    if (*curr && (*curr)->type != TOKEN_RPAREN) {
        while (1) {
            ast_node_t *arg = parse_expr(curr);
            if (!arg) {
                ast_free(args_head);
                return NULL;
            }
            if (!args_head) {
                args_head = arg;
                args_tail = arg;
            } else {
                args_tail->next = arg;
                args_tail = arg;
            }
            if (*curr && (*curr)->type == TOKEN_COMMA) {
                *curr = (*curr)->next;
            } else {
                break;
            }
        }
    }

    if (!expect(curr, TOKEN_RPAREN, "Expected ')' after function arguments")) {
        ast_free(args_head);
        return NULL;
    }
    if (!expect(curr, TOKEN_SEMICOLON, "Expected ';' after function call")) {
        ast_free(args_head);
        return NULL;
    }

    ast_node_t *call = node_create(NODE_CALL, name_tok);
    call->args = args_head;
    return call;
}

// Parse: <ident> = <expr>;
static ast_node_t *parse_assign(token_t **curr) {
    token_t *name_tok = expect(curr, TOKEN_IDENTIFIER, "Expected variable name");
    if (!name_tok) return NULL;

    if (!expect(curr, TOKEN_ASSIGN, "Expected '=' in assignment")) return NULL;

    ast_node_t *rhs = parse_expr(curr);
    if (!rhs) return NULL;

    if (!expect(curr, TOKEN_SEMICOLON, "Expected ';' after assignment")) {
        ast_free(rhs);
        return NULL;
    }

    ast_node_t *assign = node_create(NODE_ASSIGN, name_tok);
    assign->expr = rhs;
    return assign;
}

// stmt := return_stmt | if_stmt | while_stmt | var_decl | call_stmt | assign_stmt
static ast_node_t *parse_stmt(token_t **curr) {
    if (!curr || !*curr) return NULL;

    if ((*curr)->type == TOKEN_RETURN) {
        return parse_return(curr);
    }
    if ((*curr)->type == TOKEN_IF) {
        return parse_if(curr);
    }
    if ((*curr)->type == TOKEN_WHILE) {
        return parse_while(curr);
    }
    if (is_int_type(*curr)) {
        return parse_var_decl(curr);
    }
    if ((*curr)->type == TOKEN_IDENTIFIER) {
        if ((*curr)->next && (*curr)->next->type == TOKEN_LPAREN) {
            return parse_call(curr);
        }
        return parse_assign(curr);
    }

    fprintf(stderr, "Syntax Error: Unexpected token '%.*s' at start of statement\n",
            (int)(*curr)->length, (*curr)->lexeme);
    return NULL;
}

// Parse: int main() { stmt* }
ast_node_t *parser_parse(token_t *tokens) {
    if (!tokens || !tokens->next) return NULL;
    token_t *curr = tokens->next; // Skip dummy TOKEN_HEAD

    if (!expect(&curr, TOKEN_IDENTIFIER, "Expected return type (e.g., int)")) return NULL;

    token_t *func_name = expect(&curr, TOKEN_IDENTIFIER, "Expected function name");
    if (!func_name) return NULL;

    if (!expect(&curr, TOKEN_LPAREN, "Expected '(' after function name")) return NULL;
    if (!expect(&curr, TOKEN_RPAREN, "Expected ')'")) return NULL;

    int ok = 0;
    ast_node_t *body_head = parse_block(&curr, &ok);
    if (!ok) {
        return NULL;
    }

    ast_node_t *func_node = node_create(NODE_FUNC, func_name);
    func_node->body = body_head;
    return func_node;
}

static void ast_print_indent(ast_node_t *node, int depth) {
    while (node) {
        for (int i = 0; i < depth; i++) printf("  ");

        if (node->type == NODE_FUNC) {
            printf("Function: %.*s()\n", (int)node->token->length, node->token->lexeme);
            ast_print_indent(node->body, depth + 1);
        } else if (node->type == NODE_IF) {
            printf("If:\n");
            for (int i = 0; i < depth + 1; i++) printf("  ");
            printf("Cond:\n");
            ast_print_indent(node->expr, depth + 2);
            for (int i = 0; i < depth + 1; i++) printf("  ");
            printf("Then:\n");
            ast_print_indent(node->body, depth + 2);
            if (node->else_body) {
                for (int i = 0; i < depth + 1; i++) printf("  ");
                printf("Else:\n");
                ast_print_indent(node->else_body, depth + 2);
            }
        } else if (node->type == NODE_WHILE) {
            printf("While:\n");
            for (int i = 0; i < depth + 1; i++) printf("  ");
            printf("Cond:\n");
            ast_print_indent(node->expr, depth + 2);
            for (int i = 0; i < depth + 1; i++) printf("  ");
            printf("Body:\n");
            ast_print_indent(node->body, depth + 2);
        } else if (node->type == NODE_VAR_DECL) {
            printf("VarDecl: %.*s\n", (int)node->token->length, node->token->lexeme);
            if (node->expr) ast_print_indent(node->expr, depth + 1);
        } else if (node->type == NODE_ASSIGN) {
            printf("Assign: %.*s\n", (int)node->token->length, node->token->lexeme);
            ast_print_indent(node->expr, depth + 1);
        } else if (node->type == NODE_CALL) {
            printf("Call: %.*s()\n", (int)node->token->length, node->token->lexeme);
            if (node->args) ast_print_indent(node->args, depth + 1);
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
        } else if (node->type == NODE_VAR) {
            printf("Var: %.*s\n", (int)node->token->length, node->token->lexeme);
        } else if (node->type == NODE_STRING) {
            printf("String: \"%.*s\"\n", (int)node->token->length, node->token->lexeme);
        } else if (node->type == NODE_INT) {
            printf("Int: %.*s\n", (int)node->token->length, node->token->lexeme);
        }

        node = node->next;
    }
}

void ast_print(ast_node_t *node) {
    ast_print_indent(node, 0);
}

void ast_free(ast_node_t *node) {
    while (node) {
        ast_node_t *next = node->next;
        ast_free(node->left);
        ast_free(node->right);
        ast_free(node->body);
        ast_free(node->else_body);
        ast_free(node->expr);
        ast_free(node->args);
        free(node);
        node = next;
    }
}
