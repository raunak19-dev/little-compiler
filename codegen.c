#include "codegen.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct symbol {
    const char *name;
    size_t length;
    int offset;           // Negative byte offset from %rbp (e.g., 4 means -4(%rbp))
    struct symbol *next;
} symbol_t;

typedef struct {
    symbol_t *head;
    int next_offset;      // Next free stack offset in bytes
    int has_returned;     // Tracks if last statement already emitted epilogue
} codegen_ctx_t;

static symbol_t *sym_find(codegen_ctx_t *ctx, token_t *tok) {
    for (symbol_t *s = ctx->head; s != NULL; s = s->next) {
        if (s->length == tok->length && strncmp(s->name, tok->lexeme, s->length) == 0) {
            return s;
        }
    }
    return NULL;
}

static symbol_t *sym_add(codegen_ctx_t *ctx, token_t *tok) {
    if (sym_find(ctx, tok)) {
        fprintf(stderr, "Semantic Error: Variable '%.*s' already declared\n",
                (int)tok->length, tok->lexeme);
        return NULL;
    }

    symbol_t *s = calloc(1, sizeof(symbol_t));
    if (!s) return NULL;
    ctx->next_offset += 4;
    s->name = tok->lexeme;
    s->length = tok->length;
    s->offset = ctx->next_offset;
    s->next = ctx->head;
    ctx->head = s;
    return s;
}

static void sym_free(codegen_ctx_t *ctx) {
    symbol_t *s = ctx->head;
    while (s) {
        symbol_t *next = s->next;
        free(s);
        s = next;
    }
    ctx->head = NULL;
}

static int count_locals(ast_node_t *stmt) {
    int count = 0;
    while (stmt) {
        if (stmt->type == NODE_VAR_DECL) {
            count++;
        }
        stmt = stmt->next;
    }
    return count;
}

static void emit_epilogue(FILE *out) {
    fprintf(out, "    movq %%rbp, %%rsp\n");
    fprintf(out, "    popq %%rbp\n");
    fprintf(out, "    ret\n");
}

static int generate_expr(ast_node_t *node, FILE *out, codegen_ctx_t *ctx) {
    if (!node) return 0;

    if (node->type == NODE_INT) {
        fprintf(out, "    movl $%.*s, %%eax\n", (int)node->token->length, node->token->lexeme);
        return 1;
    }

    if (node->type == NODE_VAR) {
        symbol_t *s = sym_find(ctx, node->token);
        if (!s) {
            fprintf(stderr, "Semantic Error: Undefined variable '%.*s'\n",
                    (int)node->token->length, node->token->lexeme);
            return 0;
        }
        fprintf(out, "    movl -%d(%%rbp), %%eax\n", s->offset);
        return 1;
    }

    if (node->type == NODE_UNARY) {
        if (!generate_expr(node->expr, out, ctx)) return 0;
        if (node->token->type == TOKEN_MINUS) {
            fprintf(out, "    negl %%eax\n");
        }
        return 1;
    }

    if (node->type == NODE_BINOP) {
        if (!generate_expr(node->left, out, ctx)) return 0;
        fprintf(out, "    pushq %%rax\n");
        if (!generate_expr(node->right, out, ctx)) return 0;
        fprintf(out, "    movl %%eax, %%ecx\n");
        fprintf(out, "    popq %%rax\n");

        switch (node->token->type) {
            case TOKEN_PLUS:
                fprintf(out, "    addl %%ecx, %%eax\n");
                return 1;
            case TOKEN_MINUS:
                fprintf(out, "    subl %%ecx, %%eax\n");
                return 1;
            case TOKEN_STAR:
                fprintf(out, "    imull %%ecx, %%eax\n");
                return 1;
            case TOKEN_SLASH:
                fprintf(out, "    cltd\n");
                fprintf(out, "    idivl %%ecx\n");
                return 1;
            default:
                fprintf(stderr, "Codegen Error: Unsupported binary operator\n");
                return 0;
        }
    }

    fprintf(stderr, "Codegen Error: Unsupported expression node\n");
    return 0;
}

static int generate_stmt_list(ast_node_t *stmt, FILE *out, codegen_ctx_t *ctx) {
    while (stmt) {
        ctx->has_returned = 0;

        if (stmt->type == NODE_VAR_DECL) {
            symbol_t *s = sym_add(ctx, stmt->token);
            if (!s) return 0;

            if (stmt->expr) {
                if (!generate_expr(stmt->expr, out, ctx)) return 0;
                fprintf(out, "    movl %%eax, -%d(%%rbp)\n", s->offset);
            } else {
                fprintf(out, "    movl $0, -%d(%%rbp)\n", s->offset);
            }
        } else if (stmt->type == NODE_ASSIGN) {
            symbol_t *s = sym_find(ctx, stmt->token);
            if (!s) {
                fprintf(stderr, "Semantic Error: Undefined variable '%.*s'\n",
                        (int)stmt->token->length, stmt->token->lexeme);
                return 0;
            }
            if (!generate_expr(stmt->expr, out, ctx)) return 0;
            fprintf(out, "    movl %%eax, -%d(%%rbp)\n", s->offset);
        } else if (stmt->type == NODE_RETURN) {
            if (!generate_expr(stmt->expr, out, ctx)) return 0;
            emit_epilogue(out);
            ctx->has_returned = 1;
        } else {
            fprintf(stderr, "Codegen Error: Unsupported statement node\n");
            return 0;
        }

        stmt = stmt->next;
    }
    return 1;
}

static int generate_func(ast_node_t *node, FILE *out) {
    codegen_ctx_t ctx = {0};

    int local_count = count_locals(node->body);
    int raw_bytes = local_count * 4;
    // Align stack frame to 16 bytes (required by System V x86-64 ABI for calls like printf)
    int stack_size = ((raw_bytes + 15) / 16) * 16;

    fprintf(out, ".globl %.*s\n", (int)node->token->length, node->token->lexeme);
    fprintf(out, "%.*s:\n", (int)node->token->length, node->token->lexeme);

    // Function prologue
    fprintf(out, "    pushq %%rbp\n");
    fprintf(out, "    movq %%rsp, %%rbp\n");
    if (stack_size > 0) {
        fprintf(out, "    subq $%d, %%rsp\n", stack_size);
    }

    int ok = generate_stmt_list(node->body, out, &ctx);

    if (ok && !ctx.has_returned) {
        fprintf(out, "    movl $0, %%eax\n");
        emit_epilogue(out);
    }

    sym_free(&ctx);
    return ok;
}

int codegen_generate(ast_node_t *ast, const char *output_path) {
    if (!ast || ast->type != NODE_FUNC) return 0;

    FILE *out = fopen(output_path, "w");
    if (!out) {
        fprintf(stderr, "Error: Output file '%s' could not be created.\n", output_path);
        return 0;
    }

    int ok = generate_func(ast, out);
    fprintf(out, ".section .note.GNU-stack,\"\",@progbits\n");
    fclose(out);
    return ok;
}
