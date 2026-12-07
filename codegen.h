#ifndef CODEGEN_H
#define CODEGEN_H

#include "parser.h"

int codegen_generate(ast_node_t *ast, const char *output_path);

#endif
