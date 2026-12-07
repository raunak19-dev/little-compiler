#include "lexer.h"
#include <stdlib.h>
#include <ctype.h>
#include<string.h>
static token_t *token_create(char *lexeme, size_t length, token_type type) {
    token_t *t = calloc(1, sizeof(token_t));
    t->lexeme = lexeme;
    t->length = length;
    t->type = type;
    return t;
}

static void token_add(token_t **t, token_t *new_tok) {
    if (t && *t) {
        (*t)->next = new_tok;
        new_tok->prev = (*t);
    }
    if (t) {
        *t = new_tok;
    }
}

static size_t check_symbol(char *src, size_t index, token_t **last) {
    switch (src[index]) {
        case '+': {
            if (src[index + 1] == '=') {
                token_add(last, token_create(src + index, 2, TOKEN_PLUS_EQ));
                return 2;
            } else if (src[index + 1] == '+') {
                token_add(last, token_create(src + index, 2, TOKEN_PLUS_PLUS));
                return 2;
            } else {
                token_add(last, token_create(src + index, 1, TOKEN_PLUS));
                return 1;
            }
        }
        case '-': {
            if (src[index + 1] == '=') {
                token_add(last, token_create(src + index, 2, TOKEN_MINUS_EQ));
                return 2;
            } else if (src[index + 1] == '-') {
                token_add(last, token_create(src + index, 2, TOKEN_MINUS_MINUS));
                return 2;
            } else if (src[index + 1] == '>') {
                token_add(last, token_create(src + index, 2, TOKEN_ARROW));
                return 2;
            } else {
                token_add(last, token_create(src + index, 1, TOKEN_MINUS));
                return 1;
            }
        }
        case '/': {
            if (src[index + 1] == '=') {
                token_add(last, token_create(src + index, 2, TOKEN_SLASH_EQ));
                return 2;
            } else {
                token_add(last, token_create(src + index, 1, TOKEN_SLASH));
                return 1;
            }
        }
        case '*': {
            if (src[index + 1] == '=') {
                token_add(last, token_create(src + index, 2, TOKEN_STAR_EQ));
                return 2;
            } else {
                token_add(last, token_create(src + index, 1, TOKEN_STAR));
                return 1;
            }
        }
        case '>': {
            if (src[index + 1] == '=') {
                token_add(last, token_create(src + index, 2, TOKEN_GREATER_EQ));
                return 2;
            } else if (src[index + 1] == '>') {
                if (src[index + 2] == '=') {
                    token_add(last, token_create(src + index, 3, TOKEN_RSHIFT_EQ));
                    return 3;
                } else {
                    token_add(last, token_create(src + index, 2, TOKEN_RSHIFT));
                    return 2;
                }
            } else {
                token_add(last, token_create(src + index, 1, TOKEN_GREATER));
                return 1;
            }
        }
        case '<': {
            if (src[index + 1] == '=') {
                token_add(last, token_create(src + index, 2, TOKEN_LESS_EQ));
                return 2;
            } else if (src[index + 1] == '<') {
                if (src[index + 2] == '=') {
                    token_add(last, token_create(src + index, 3, TOKEN_LSHIFT_EQ));
                    return 3;
                } else {
                    token_add(last, token_create(src + index, 2, TOKEN_LSHIFT));
                    return 2;
                }
            } else {
                token_add(last, token_create(src + index, 1, TOKEN_LESS));
                return 1;
            }
        }
        case '!': {
            if (src[index + 1] == '=') {
                token_add(last, token_create(src + index, 2, TOKEN_NOT_EQ));
                return 2;
            } else {
                token_add(last, token_create(src + index, 1, TOKEN_NOT));
                return 1;
            }
        }
        case '=': {
            if (src[index + 1] == '=') {
                token_add(last, token_create(src + index, 2, TOKEN_EQUAL));
                return 2;
            } else {
                token_add(last, token_create(src + index, 1, TOKEN_ASSIGN));
                return 1;
            }
        }
        case '|': {
            if (src[index + 1] == '=') {
                token_add(last, token_create(src + index, 2, TOKEN_BOR_EQ));
                return 2;
            } else if (src[index + 1] == '|') {
                token_add(last, token_create(src + index, 2, TOKEN_OR));
                return 2;
            } else {
                token_add(last, token_create(src + index, 1, TOKEN_BOR));
                return 1;
            }
        }
        case '^': {
            if (src[index + 1] == '=') {
                token_add(last, token_create(src + index, 2, TOKEN_XOR_EQ));
                return 2;
            } else {
                token_add(last, token_create(src + index, 1, TOKEN_XOR));
                return 1;
            }
        }
        case '{':
            token_add(last, token_create(src + index, 1, TOKEN_LCURLY));
            return 1;
        case '}':
            token_add(last, token_create(src + index, 1, TOKEN_RCURLY));
            return 1;
        case '(':
            token_add(last, token_create(src + index, 1, TOKEN_LPAREN));
            return 1;
        case ')':
            token_add(last, token_create(src + index, 1, TOKEN_RPAREN));
            return 1;
        case '[':
            token_add(last, token_create(src + index, 1, TOKEN_LSQUARE));
            return 1;
        case ']':
            token_add(last, token_create(src + index, 1, TOKEN_RSQUARE));
            return 1;
        case ';':
            token_add(last, token_create(src + index, 1, TOKEN_SEMICOLON));
            return 1;
        case ':':
            token_add(last, token_create(src + index, 1, TOKEN_COLON));
            return 1;
        case ',':
            token_add(last, token_create(src + index, 1, TOKEN_COMMA));
            return 1;
        case '.':
            token_add(last, token_create(src + index, 1, TOKEN_DOT));
            return 1;
        default:
            return 0;
    }
}
static token_type check_keyword(char *str, size_t length) {
    switch (length) {
        case 2:
            if (strncmp(str, "if", 2) == 0) return TOKEN_IF;
            if (strncmp(str, "do", 2) == 0) return TOKEN_DO;
            break;
        case 3:
            if (strncmp(str, "for", 3) == 0) return TOKEN_FOR;
            break;
        case 4:
            if (strncmp(str, "else", 4) == 0) return TOKEN_ELSE;
            if (strncmp(str, "true", 4) == 0) return TOKEN_TRUE;
            if (strncmp(str, "case", 4) == 0) return TOKEN_CASE;
            if (strncmp(str, "enum", 4) == 0) return TOKEN_ENUM;
            if (strncmp(str, "goto", 4) == 0) return TOKEN_GOTO;
            break;
        case 5:
            if (strncmp(str, "false", 5) == 0) return TOKEN_FALSE;
            if (strncmp(str, "while", 5) == 0) return TOKEN_WHILE;
            if (strncmp(str, "break", 5) == 0) return TOKEN_BREAK;
            if (strncmp(str, "const", 5) == 0) return TOKEN_CONST;
            if (strncmp(str, "union", 5) == 0) return TOKEN_UNION;
            break;
        case 6:
            if (strncmp(str, "return", 6) == 0) return TOKEN_RETURN;
            if (strncmp(str, "extern", 6) == 0) return TOKEN_EXTERN;
            if (strncmp(str, "inline", 6) == 0) return TOKEN_INLINE;
            if (strncmp(str, "signed", 6) == 0) return TOKEN_SIGNED;
            if (strncmp(str, "static", 6) == 0) return TOKEN_STATIC;
            if (strncmp(str, "struct", 6) == 0) return TOKEN_STRUCT;
            if (strncmp(str, "switch", 6) == 0) return TOKEN_SWITCH;
            break;
        case 7:
            if (strncmp(str, "typedef", 7) == 0) return TOKEN_TYPEDEF;
            break;
        case 8:
            if (strncmp(str, "unsigned", 8) == 0) return TOKEN_UNSIGNED;
            if (strncmp(str, "volatile", 8) == 0) return TOKEN_VOLATILE;
            break;
    }
    return TOKEN_IDENTIFIER;
}

token_t *lexer_parse(char *src) {
    size_t index = 0;
    token_t *head = token_create(src, 0, TOKEN_HEAD);
    token_t *last = head;

    while (src[index] != '\0') {
        if (isspace((unsigned char)src[index])) {
            index++;
            continue;
        }
        if ((src[index] == '/' && src[index + 1] == '/') || src[index] == '#') {
            while (src[index] != '\n' && src[index] != '\0') {
                index++;
            }
            continue;
        }

        size_t skip = check_symbol(src, index, &last);
        if (skip) {
            index += skip;
            continue;
        }

        if (src[index] == '\'') {
            if (src[index + 2] != '\'' && src[index + 1] != '\\') {
                return NULL;
            }
            token_add(&last, token_create(src + index + 1, 1, TOKEN_CHAR));
            index += 3;
            continue;
        }

        if (src[index] == '\"') {
            index++;
            char *string_start = src + index;
            size_t string_length = index;
            while (src[index++] != '\"') {
                if (src[index] == '\0') {
                    return NULL;
                }
            }
            string_length = index - string_length - 1;
            token_add(&last, token_create(string_start, string_length, TOKEN_STRING));
            continue;
        }

        if (isalpha((unsigned char)src[index]) || src[index] == '_') {
            char *identifier_start = src + index;
            size_t identifier_length = index;
            while (isalnum((unsigned char)src[index]) || src[index] == '_') {
                index++;
            }
            identifier_length = index - identifier_length;
             token_type type = check_keyword(identifier_start, identifier_length);
            token_add(&last, token_create(identifier_start, identifier_length, type));
            continue;
        }

        if (isdigit((unsigned char)src[index])) {
            char *number_start = src + index;
            size_t number_length = index;
            uint8_t is_float = 0;

            if (src[index] == '0' && (src[index + 1] == 'x' || src[index + 1] == 'o' || src[index + 1] == 'b')) {
                char base = src[index + 1];
                index += 2;

                if (base == 'x') {
                    while (isxdigit((unsigned char)src[index])) {
                        index++;
                    }
                } else if (base == 'o') {
                    while (src[index] >= '0' && src[index] <= '7') {
                        index++;
                    }
                } else if (base == 'b') {
                    while (src[index] == '0' || src[index] == '1') {
                        index++;
                    }
                }
            } else {
                while (isdigit((unsigned char)src[index]) || src[index] == '.') {
                    if (src[index] == '.') {
                        if (is_float) {
                            return NULL;
                        }
                        is_float = 1;
                    }
                    index++;
                }
            }

            number_length = index - number_length;
            token_add(&last, token_create(number_start, number_length, is_float ? TOKEN_FLOAT : TOKEN_INTEGER));
            continue;
        }

        index++;
    }
    return head;
}
