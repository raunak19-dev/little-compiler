include config.mk

SRC := lc.c lexer.c parser.c codegen.c
OBJ := $(SRC:.c=.o)

all: $(OBJ)
	$(CC) $(OBJ) -o lc

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

.PHONY: clean
clean:
	@rm -rfv $(OBJ) lc
