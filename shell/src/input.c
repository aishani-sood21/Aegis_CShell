

#include "headers.h"
#include <ctype.h>
#include <string.h>

int takeinput(char *input) {
    if (fgets(input, SHELL_MAX_INPUT, stdin) == NULL) {
        // If fgets returns NULL, it's either an error or EOF (Ctrl+D)
        // The check for EOF should be handled in main or a signal handler.
        // For now, let's just exit.
        return 0;
    }

    // Remove the trailing newline character
    input[strcspn(input, "\n")] = '\0';

    // Trim leading and trailing whitespace
    char *start = input;
    while (isspace(*start)) {
        start++;
    }

    if (*start == '\0') {
        input[0] = '\0'; // Set input to empty string if only whitespace
        return 1;
    }

    char *end = start + strlen(start) - 1;
    while (end > start && isspace(*end)) {
        *end-- = '\0';
    }

    // If the string was trimmed from the start, move it back to the beginning
    if (start != input) {
        memmove(input, start, strlen(start) + 1);
    }

    return 1; // Indicate successful input read
}