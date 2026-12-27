include config.mk

SRC := lc.c lexer.c parser.c codegen.c
OBJ := $(SRC:.c=.o)

.PHONY: all clean test

all: lc

lc: $(OBJ)
	$(CC) $(OBJ) -o lc

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

test: lc
	@./tests.sh

clean:
	@rm -rfv $(OBJ) lc out out.s
