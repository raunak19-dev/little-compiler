#include "codegen.h"
#include <stdio.h>

static void generate_node(ast_node_t *node, FILE *out) {
    if (!node) return;

    if (node->type == NODE_FUNC) {
        fprintf(out, ".globl %.*s\n", (int)node->token->length, node->token->lexeme);
        fprintf(out, "%.*s:\n", (int)node->token->length, node->token->lexeme);
        generate_node(node->body, out);
    } else if (node->type == NODE_RETURN) {
        generate_node(node->expr, out);
        fprintf(out, "    ret\n");
    } else if (node->type == NODE_INT) {
        fprintf(out, "    movl $%.*s, %%eax\n", (int)node->token->length, node->token->lexeme);
    } else if (node->type == NODE_UNARY) {
        generate_node(node->expr, out);
        if (node->token->type == TOKEN_MINUS) {
            fprintf(out, "    negl %%eax\n");
        }
    } else if (node->type == NODE_BINOP) {
        // 1. Evaluate left side -> result in %eax
        generate_node(node->left, out);
        // 2. Save left result on CPU stack
        fprintf(out, "    pushq %%rax\n");
        // 3. Evaluate right side -> result in %eax
        generate_node(node->right, out);
        // 4. Move right result to %ecx, restore left result to %eax
        fprintf(out, "    movl %%eax, %%ecx\n");
        fprintf(out, "    popq %%rax\n");

        // 5. Perform operation (left <op> right -> %eax)
        switch (node->token->type) {
            case TOKEN_PLUS:
                fprintf(out, "    addl %%ecx, %%eax\n");
                break;
            case TOKEN_MINUS:
                fprintf(out, "    subl %%ecx, %%eax\n");
                break;
            case TOKEN_STAR:
                fprintf(out, "    imull %%ecx, %%eax\n");
                break;
            case TOKEN_SLASH:
                fprintf(out, "    cltd\n");
                fprintf(out, "    idivl %%ecx\n");
                break;
            default:
                break;
        }
    }
}

int codegen_generate(ast_node_t *ast, const char *output_path) {
    FILE *out = fopen(output_path, "w");
    if (!out) {
        fprintf(stderr, "Error: Output file '%s' could not be created.\n", output_path);
        return 0;
    }

    generate_node(ast, out);
    fprintf(out, ".section .note.GNU-stack,\"\",@progbits\n");
    fclose(out);
    return 1;
}
