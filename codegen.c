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
    }
}

int codegen_generate(ast_node_t *ast, const char *output_path) {
    FILE *out = fopen(output_path, "w");
    if (!out) {
        fprintf(stderr, "Error: Output file '%s' nahi ban payi.\n", output_path);
        return 0;
    }

    generate_node(ast, out);
    fprintf(out, ".section .note.GNU-stack,\"\",@progbits\n");
    fclose(out);
    return 1;
}
