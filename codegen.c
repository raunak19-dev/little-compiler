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

typedef struct str_lit {
    int id;
    const char *data;
    size_t length;
    struct str_lit *next;
} str_lit_t;

typedef struct {
    symbol_t *sym_head;
    str_lit_t *str_head;
    str_lit_t *str_tail;
    int next_offset;
    int next_str_id;
    int next_label_id;
    int has_returned;
} codegen_ctx_t;

static symbol_t *sym_find(codegen_ctx_t *ctx, token_t *tok) {
    for (symbol_t *s = ctx->sym_head; s != NULL; s = s->next) {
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
    s->next = ctx->sym_head;
    ctx->sym_head = s;
    return s;
}

static int str_add(codegen_ctx_t *ctx, token_t *tok) {
    str_lit_t *lit = calloc(1, sizeof(str_lit_t));
    if (!lit) return -1;
    lit->id = ctx->next_str_id++;
    lit->data = tok->lexeme;
    lit->length = tok->length;

    if (!ctx->str_head) {
        ctx->str_head = lit;
        ctx->str_tail = lit;
    } else {
        ctx->str_tail->next = lit;
        ctx->str_tail = lit;
    }
    return lit->id;
}

static void ctx_free(codegen_ctx_t *ctx) {
    symbol_t *s = ctx->sym_head;
    while (s) {
        symbol_t *next = s->next;
        free(s);
        s = next;
    }
    str_lit_t *lit = ctx->str_head;
    while (lit) {
        str_lit_t *next = lit->next;
        free(lit);
        lit = next;
    }
    ctx->sym_head = NULL;
    ctx->str_head = NULL;
    ctx->str_tail = NULL;
}

static int count_locals(ast_node_t *stmt) {
    int count = 0;
    while (stmt) {
        if (stmt->type == NODE_VAR_DECL) {
            count++;
        } else if (stmt->type == NODE_IF) {
            count += count_locals(stmt->body);
            count += count_locals(stmt->else_body);
        } else if (stmt->type == NODE_WHILE) {
            count += count_locals(stmt->body);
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

static void emit_rodata(FILE *out, codegen_ctx_t *ctx) {
    if (!ctx->str_head) return;
    fprintf(out, ".section .rodata\n");
    for (str_lit_t *lit = ctx->str_head; lit != NULL; lit = lit->next) {
        fprintf(out, ".LC%d:\n", lit->id);
        fprintf(out, "    .string \"%.*s\"\n", (int)lit->length, lit->data);
    }
}

static int generate_expr(ast_node_t *node, FILE *out, codegen_ctx_t *ctx) {
    if (!node) return 0;

    if (node->type == NODE_INT) {
        fprintf(out, "    movl $%.*s, %%eax\n", (int)node->token->length, node->token->lexeme);
        return 1;
    }

    if (node->type == NODE_STRING) {
        int id = str_add(ctx, node->token);
        if (id < 0) return 0;
        fprintf(out, "    leaq .LC%d(%%rip), %%rax\n", id);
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
            case TOKEN_EQUAL:
                fprintf(out, "    cmpl %%ecx, %%eax\n");
                fprintf(out, "    sete %%al\n");
                fprintf(out, "    movzbl %%al, %%eax\n");
                return 1;
            case TOKEN_NOT_EQ:
                fprintf(out, "    cmpl %%ecx, %%eax\n");
                fprintf(out, "    setne %%al\n");
                fprintf(out, "    movzbl %%al, %%eax\n");
                return 1;
            case TOKEN_LESS:
                fprintf(out, "    cmpl %%ecx, %%eax\n");
                fprintf(out, "    setl %%al\n");
                fprintf(out, "    movzbl %%al, %%eax\n");
                return 1;
            case TOKEN_LESS_EQ:
                fprintf(out, "    cmpl %%ecx, %%eax\n");
                fprintf(out, "    setle %%al\n");
                fprintf(out, "    movzbl %%al, %%eax\n");
                return 1;
            case TOKEN_GREATER:
                fprintf(out, "    cmpl %%ecx, %%eax\n");
                fprintf(out, "    setg %%al\n");
                fprintf(out, "    movzbl %%al, %%eax\n");
                return 1;
            case TOKEN_GREATER_EQ:
                fprintf(out, "    cmpl %%ecx, %%eax\n");
                fprintf(out, "    setge %%al\n");
                fprintf(out, "    movzbl %%al, %%eax\n");
                return 1;
            default:
                fprintf(stderr, "Codegen Error: Unsupported binary operator\n");
                return 0;
        }
    }

    fprintf(stderr, "Codegen Error: Unsupported expression node\n");
    return 0;
}

static int generate_call(ast_node_t *node, FILE *out, codegen_ctx_t *ctx) {
    static const char *arg_regs[6] = { "%rdi", "%rsi", "%rdx", "%rcx", "%r8", "%r9" };

    int argc = 0;
    for (ast_node_t *arg = node->args; arg != NULL; arg = arg->next) {
        if (argc >= 6) {
            fprintf(stderr, "Codegen Error: Too many arguments to '%.*s' (max 6)\n",
                    (int)node->token->length, node->token->lexeme);
            return 0;
        }
        if (!generate_expr(arg, out, ctx)) return 0;
        fprintf(out, "    pushq %%rax\n");
        argc++;
    }

    // Pop arguments in reverse order into System V x86-64 ABI registers
    for (int i = argc - 1; i >= 0; i--) {
        fprintf(out, "    popq %s\n", arg_regs[i]);
    }

    // Variadic functions like printf expect %al = number of XMM vector args (0 for int/string)
    fprintf(out, "    movl $0, %%eax\n");
    fprintf(out, "    call %.*s@PLT\n", (int)node->token->length, node->token->lexeme);
    return 1;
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
        } else if (stmt->type == NODE_CALL) {
            if (!generate_call(stmt, out, ctx)) return 0;
        } else if (stmt->type == NODE_IF) {
            int label_id = ctx->next_label_id++;
            if (!generate_expr(stmt->expr, out, ctx)) return 0;
            fprintf(out, "    cmpl $0, %%eax\n");

            if (stmt->else_body) {
                fprintf(out, "    je .L_else_%d\n", label_id);
                if (!generate_stmt_list(stmt->body, out, ctx)) return 0;
                fprintf(out, "    jmp .L_end_%d\n", label_id);
                fprintf(out, ".L_else_%d:\n", label_id);
                if (!generate_stmt_list(stmt->else_body, out, ctx)) return 0;
                fprintf(out, ".L_end_%d:\n", label_id);
            } else {
                fprintf(out, "    je .L_end_%d\n", label_id);
                if (!generate_stmt_list(stmt->body, out, ctx)) return 0;
                fprintf(out, ".L_end_%d:\n", label_id);
            }
            ctx->has_returned = 0;
        } else if (stmt->type == NODE_WHILE) {
            int label_id = ctx->next_label_id++;
            fprintf(out, ".L_start_%d:\n", label_id);
            if (!generate_expr(stmt->expr, out, ctx)) return 0;
            fprintf(out, "    cmpl $0, %%eax\n");
            fprintf(out, "    je .L_end_%d\n", label_id);
            if (!generate_stmt_list(stmt->body, out, ctx)) return 0;
            fprintf(out, "    jmp .L_start_%d\n", label_id);
            fprintf(out, ".L_end_%d:\n", label_id);
            ctx->has_returned = 0;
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

static int generate_func(ast_node_t *node, FILE *out, codegen_ctx_t *ctx) {
    int local_count = count_locals(node->body);
    int raw_bytes = local_count * 4;
    // Align stack frame to 16 bytes (required by System V x86-64 ABI for calls like printf)
    int stack_size = ((raw_bytes + 15) / 16) * 16;

    fprintf(out, ".text\n");
    fprintf(out, ".globl %.*s\n", (int)node->token->length, node->token->lexeme);
    fprintf(out, "%.*s:\n", (int)node->token->length, node->token->lexeme);

    // Function prologue
    fprintf(out, "    pushq %%rbp\n");
    fprintf(out, "    movq %%rsp, %%rbp\n");
    if (stack_size > 0) {
        fprintf(out, "    subq $%d, %%rsp\n", stack_size);
    }

    int ok = generate_stmt_list(node->body, out, ctx);

    if (ok && !ctx->has_returned) {
        fprintf(out, "    movl $0, %%eax\n");
        emit_epilogue(out);
    }

    return ok;
}

int codegen_generate(ast_node_t *ast, const char *output_path) {
    if (!ast || ast->type != NODE_FUNC) return 0;

    FILE *out = fopen(output_path, "w");
    if (!out) {
        fprintf(stderr, "Error: Output file '%s' could not be created.\n", output_path);
        return 0;
    }

    codegen_ctx_t ctx = {0};
    int ok = generate_func(ast, out, &ctx);
    if (ok) {
        emit_rodata(out, &ctx);
        fprintf(out, ".section .note.GNU-stack,\"\",@progbits\n");
    }

    ctx_free(&ctx);
    fclose(out);
    if (!ok) remove(output_path);
    return ok;
}
