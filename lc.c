#include <stdio.h>
#include <stdlib.h>
#include"lexer.h"
#include"parser.h"
#include"codegen.h"

static char *read_file(const char *path) {
    FILE *file = fopen(path, "rb");
    if (!file) {
        fprintf(stderr, "Error: File '%s' open nahi ho payi.\n", path);
        return NULL;
    }

    fseek(file, 0, SEEK_END);
    long length = ftell(file);
    rewind(file);

    char *buffer = malloc(length + 1);
    if (!buffer) {
        fclose(file);
        return NULL;
    }

    size_t read_bytes = fread(buffer, 1, length, file);
    buffer[read_bytes] = '\0';
    fclose(file);
    return buffer;
}
static void tokens_free(token_t *head) {
    while (head) {
        token_t *next = head->next;
        free(head);
        head = next;
    }
}
int main(int argc, char **argv) {
    if (argc < 2) {
        printf("Usage: %s <source_file>\n", argv[0]);
        return 1;
    }

    char *src = read_file(argv[1]);
    if (!src) {
        return 1;
    }

    token_t *tokens = lexer_parse(src);
    if (!tokens) {
        printf("Lexar error!\n");
        free(src);
        return 1;
    }
    ast_node_t *ast = parser_parse(tokens);
    if (!ast) {
        tokens_free(tokens);
        free(src);
        return 1;
    }
    ast_print(ast);
     if (!codegen_generate(ast, "out.s")) {
        ast_free(ast);
        tokens_free(tokens);
        free(src);
        return 1;
    }
     printf("Generated out.s successfully!\n");

    // Yeh 4 lines zaroor honi chahiye:
    ast_free(ast);
    tokens_free(tokens);
    free(src);
    return 0;
}
