
#include "ShellE.h"
#include "jobs.h"
#include "parse.h"
#include <ctype.h>

// Enhanced tokenizer that properly handles all operators and whitespace
char** tokenize_command_line(const char *input, int *argc) {
    char **tokens = malloc(256 * sizeof(char*));
    *argc = 0;
    
    const char *p = input;
    char buffer[1024];
    int buf_idx = 0;
    
    while (*p) {
        // Skip leading whitespace
        while (isspace(*p)) p++;
        if (!*p) break;
        
        buf_idx = 0;
        
        // Handle operators
        if (*p == '|') {
            tokens[(*argc)++] = strdup("|");
            p++;
        }
        else if (*p == ';') {
            tokens[(*argc)++] = strdup(";");
            p++;
        }
        else if (*p == '&') {
            if (*(p+1) == '&') {
                tokens[(*argc)++] = strdup("&&");
                p += 2;
            } else {
                tokens[(*argc)++] = strdup("&");
                p++;
            }
        }
        else if (*p == '<') {
            tokens[(*argc)++] = strdup("<");
            p++;
        }
        else if (*p == '>') {
            if (*(p+1) == '>') {
                tokens[(*argc)++] = strdup(">>");
                p += 2;
            } else {
                tokens[(*argc)++] = strdup(">");
                p++;
            }
        }
        else {
            // Handle regular arguments (including quoted strings)
            if (*p == '"') {
                p++; // Skip opening quote
                while (*p && *p != '"') {
                    buffer[buf_idx++] = *p++;
                }
                if (*p == '"') p++; // Skip closing quote
            } else if (*p == '\'') {
                p++; // Skip opening quote
                while (*p && *p != '\'') {
                    buffer[buf_idx++] = *p++;
                }
                if (*p == '\'') p++; // Skip closing quote
            } else {
                // Regular token until whitespace or operator
                while (*p && !isspace(*p) && !strchr("|&;<>", *p)) {
                    buffer[buf_idx++] = *p++;
                }
            }
            
            buffer[buf_idx] = '\0';
            if (buf_idx > 0) {
                tokens[(*argc)++] = strdup(buffer);
            }
        }
    }
    
    tokens[*argc] = NULL;
    return tokens;
}

// Main execute_command function
void execute_command(char *input, int background) {
    if (input == NULL || strlen(input) == 0) return;
    
    // Tokenize the entire command line properly
    int argc;
    char **args = tokenize_command_line(input, &argc);
    
    if (argc == 0) {
        free(args);
        return;
    }
    
    // Check if we have sequential commands (;, &&)
    int has_sequential = 0;
    for (int i = 0; i < argc; i++) {
        if (strcmp(args[i], ";") == 0 || strcmp(args[i], "&&") == 0) {
            has_sequential = 1;
            break;
        }
    }
    
    // IMPORTANT: If we have sequential commands, ignore the parser's background flag
    // The background handling should be done per command in the sequential executor
    if (has_sequential) {
        execute_sequential_commands(args);
    } else if (background) {
        // Simple background command (no semicolons)
        // Remove trailing & if present (already handled by parser)
        if (argc > 0 && strcmp(args[argc-1], "&") == 0) {
            free(args[argc-1]);
            args[argc-1] = NULL;
            argc--;
        }
        execute_bg_jobs(args);
    } else {
        // Simple foreground command
        execute_command_with_pipes_and_redirection(args);
    }
    
    // Free allocated memory
    for (int i = 0; i < argc; i++) {
        free(args[i]);
    }
    free(args);
}