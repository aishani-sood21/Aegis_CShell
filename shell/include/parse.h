#ifndef PARSE_H
#define PARSE_H


// ------------ Tokenizer for Shell Commands--------
typedef enum{
    TOK_NAME,
    TOK_PIPE,      // |
    TOK_AND,       // &
    TOK_SEMI,      // ;
    TOK_INPUT,     // <
    TOK_OUTPUT,    // >
    TOK_APPEND,    // >>
    TOK_END
}TokenType;


typedef struct{
    TokenType type;
    char text[256]; // assuming max token length
}Token;

int tokenize(const char *input, Token tokens[]);
// ---------------- Parser ----------------
typedef struct {
    Token *tokens;
    int pos;
} Parser;



typedef struct {
    int valid;
    int background;
    Token* tokens;
    int token_count;
} parse_result;


// helpers
Token *peek(Parser *ps);
Token *advance(Parser *ps);


// Returns 1 if the input is a valid shell command, 0 otherwise
int is_valid_command(const char *input, int* bg);

parse_result parse_command(char *input);
#endif
