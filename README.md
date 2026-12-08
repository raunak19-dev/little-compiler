# Little Compiler (`lc`)

A lightweight, end-to-end compiler written from scratch in C (C99) that compiles a C-like source language into x86-64 assembly on Linux.

## Architecture
1. **Lexer (`lexer.c`, `lexer.h`)**: Tokenizes source code into a doubly linked list of tokens (keywords, identifiers, integers, floats, hex/octal/binary literals, strings, characters, and operators).
2. **Parser (`parser.c`, `parser.h`)**: Validates syntax rules and constructs an Abstract Syntax Tree (AST).
3. **Code Generator (`codegen.c`, `codegen.h`)**: Emits x86-64 assembly (`out.s`) from the AST.

## Build & Run
```bash
make
./lc examples/text.lc
gcc out.s -o out
./out; echo \$?
```
