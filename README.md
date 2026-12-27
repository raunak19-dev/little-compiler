# Little Compiler (`lc`)

A lightweight, end-to-end compiler written from scratch in **C (C99)** with zero external compiler libraries. It compiles a C-like source language directly into **x86-64 AT&T assembly** on Linux, links via `gcc`, and produces native executables.

```text
source (.lc)  ──▶  Lexer  ──▶  Parser (AST)  ──▶  x86-64 Codegen (out.s)  ──▶  gcc  ──▶  ELF binary
```

## Supported Features
- **Arithmetic & Precedence:** `+`, `-`, `*`, `/`, unary `-`, and parentheses `(...)` via recursive descent parsing and stack-based x86-64 evaluation (`addl`, `subl`, `imull`, `cltd` + `idivl`, `negl`).
- **Local Variables & Assignments:** `int x = <expr>;`, uninitialized `int x;` (defaults to `0`), and re-assignment `x = <expr>;` backed by a linked-list **symbol table** and **16-byte aligned stack frames** (`%rbp` offsets).
- **Strings & `printf` Calls:** String literals emitted in `.section .rodata` with RIP-relative addressing (`leaq .LC0(%rip), %rax`) and **System V AMD64 calling convention** (`%rdi`, `%rsi`, `%rdx`, `%rcx`, `%r8`, `%r9`, `movl $0, %eax`, `call printf@PLT`).
- **Comparisons & Control Flow:** `==`, `!=`, `<`, `<=`, `>`, `>=` (`cmpl` + `setcc` + `movzbl`), `if` / `else if` / `else`, and nested `while` loops using unique auto-generated labels.
- **Error Diagnostics:** Syntax and semantic checks (undefined variables, duplicate declarations) with strict `-Wall -Wextra -pedantic -std=c99` builds and clean heap deallocation (`ast_free`, `tokens_free`, `ctx_free`).

## Architecture
| File | Responsibility |
|---|---|
| `lc.c` | Driver: reads source file, runs lexer → parser → AST print → codegen, frees memory |
| `lexer.c`, `lexer.h` | Tokenizes source code into a doubly linked list (keywords, identifiers, integers, floats, hex/octal/binary, strings, chars, operators) |
| `parser.c`, `parser.h` | Recursive descent parser building the AST with operator precedence and blocks |
| `codegen.c`, `codegen.h` | Symbol table, 16-byte aligned stack frame, `.rodata` pool, and x86-64 AT&T assembly emitter |
| `tests.sh` | Automated end-to-end test suite (33 tests covering expressions, variables, `printf`, control flow, examples, and semantic errors) |
| `Makefile`, `config.mk` | Strict C99 build (`all`, `test`, `clean`) |

## Build, Run & Test

```bash
# Build compile
make

# Compile and run any example
./lc examples/loops.lc
gcc out.s -o out
./out

# Run the full automated test suite (33 tests)
make test

# Remove build and output artifacts
make clean
```

### Demo Output (`examples/loops.lc`)
```text
Fibonacci: 0 1 1 2 3 5 8 
Factorial(5) = 120
Check: PASS
```

### Other Examples
| File | Demonstrates | Expected Result |
|---|---|---|
| `examples/math.lc` | Precedence, parentheses, division | Exit code `80` |
| `examples/vars.lc` | Local variables & re-assignment | Exit code `70` |
| `examples/text.lc` | Variables + `printf` `.rodata` call | `Value of c is 40 ` |
| `examples/loops.lc` | `while` loops, `if/else`, Fibonacci & Factorial | Printed output above |

## Environment
- Tested on **Linux / WSL (Ubuntu)** x86-64 with `gcc` and GNU Make.
- Compiled binaries use the System V AMD64 ABI and include `.section .note.GNU-stack,"",@progbits` for modern GNU linker compatibility.
