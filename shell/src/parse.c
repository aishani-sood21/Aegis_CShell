#include <stdio.h>
#include <string.h>
#include <ctype.h>
#include <stdlib.h>
#include "parse.h"



// Function to tokenize the input string into tokens
int tokenize(const char *input, Token tokens[]) {
    int count = 0;
    const char *p = input;

    while (*p) {
        // skip whitespace
        while (isspace((unsigned char)*p)) p++;
        if (!*p) break;

        if (*p == '|') {
            tokens[count++] = (Token){TOK_PIPE, NULL};
            p++;
        } else if (*p == '&') {
            tokens[count++] = (Token){TOK_AND, NULL};
            p++;
        } else if (*p == ';') {
            tokens[count++] = (Token){TOK_SEMI, NULL};
            p++;
        } else if (*p == '<') {
            tokens[count++] = (Token){TOK_INPUT, NULL};
            p++;
        } else if (*p == '>') {
            if (*(p+1) == '>') {
                tokens[count++] = (Token){TOK_APPEND, NULL};
                p += 2;
            } else {
                tokens[count++] = (Token){TOK_OUTPUT, NULL};
                p++;
            }
        } else {
            // parse name
            const char *start = p;
            while (*p && !isspace((unsigned char)*p) && !strchr("|&;<>", *p)) {
                p++;
            }
            int len = p - start;
            char *text = malloc(len + 1);
            strncpy(text, start, len);
            text[len] = '\0';
            tokens[count++] = (Token){TOK_NAME, text};
        }
    }
    tokens[count++] = (Token){TOK_END, NULL};
    return count;
}

//###### LLM Generated Code Begins ######
Token *peek(Parser *ps) { return &ps->tokens[ps->pos]; }
Token *advance(Parser *ps) { return &ps->tokens[ps->pos++]; }

//#######LLM Generated Code Ends #######

// // Helper to skip whitespace
// static const char* skip_ws(const char* s){
//     while (*s && isspace((unsigned char)*s)) {
//         s++;
//     }
//     return s;
// }




// name -> r"[^|&><;]+"

int parse_name(Parser *ps) {
    if (peek(ps)->type == TOK_NAME) {
        advance(ps);
        return 1;
    }
    return 0;
}


int parse_input(Parser *ps) {
    if (peek(ps)->type == TOK_INPUT) {
        advance(ps);
        return parse_name(ps);
    }
    return 0;
}



int parse_output(Parser *ps) {
    if (peek(ps)->type == TOK_OUTPUT || peek(ps)->type == TOK_APPEND) {
        advance(ps);
        return parse_name(ps);
    }
    return 0;
}

int parse_atomic(Parser *ps) {
    if (!parse_name(ps)) return 0;
    while (1) {
        if (parse_name(ps)) continue;
        if (parse_input(ps)) continue;
        if (parse_output(ps)) continue;
        break;
    }
    return 1;
}



int parse_cmd_group(Parser *ps) {
    if (!parse_atomic(ps)) return 0;
    while (peek(ps)->type == TOK_PIPE) {
        advance(ps);
        if (!parse_atomic(ps)) return 0;
    }
    return 1;
}


int parse_shell_cmd(Parser *ps, int *background) {
    if (!parse_cmd_group(ps)) return 0;

    while (peek(ps)->type == TOK_AND || peek(ps)->type == TOK_SEMI) {
        TokenType op = peek(ps)->type;
        advance(ps);
        if (peek(ps)->type == TOK_END && op == TOK_AND) {
            *background = 1;
            return 1;
        }
        if (!parse_cmd_group(ps)) return 0;
    }

    if (peek(ps)->type == TOK_AND) {
        advance(ps);
        *background = 1;
    } else {
        *background = 0;
    }

    return peek(ps)->type == TOK_END;
}



parse_result parse_command(char *input) {
    Token tokens[256];
    int n = tokenize(input, tokens);

    Parser ps = {tokens, 0};
    parse_result res = {0, 0};

    int bg = 0;
    res.valid = parse_shell_cmd(&ps, &bg);
    res.background = bg;

    res.tokens = malloc(sizeof(Token) * n);
    for (int i = 0; i < n; i++) {
        res.tokens[i] = tokens[i];
    }
    res.token_count = n;
    return res;
}


int is_valid_command(const char *input, int *background) {
    Token tokens[256];
    int n = tokenize(input, tokens);

    Parser ps = {tokens, 0};
    return parse_shell_cmd(&ps, background);
}