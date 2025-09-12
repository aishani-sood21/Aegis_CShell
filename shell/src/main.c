// #include "headers.h"

// #include "ShellE.h"

// int main()
// {
//     char input[SHELL_MAX_INPUT];


//     setup();
    
//     // printf("Welcome to Mini Shell!\n");
//     // printf("Type 'exit' to quit.\n\n");
//     int bg=0;


//     while (1) {
//         // Display prompt
        
//         prompt();
//         char input[SHELL_MAX_INPUT];
        
//         takeinput(input);
//     }
    
//     return 0;
// }
#include "headers.h"
#include "ShellE.h" // Assuming this contains takeinput, is_valid_command, etc.
#include "jobs.h"   // For background job checking
#include "signals.h" // For signal handling

int main() {
    setup_prompt_home();
    hop_set_home();

    while (1) {
        // Step 1: Check for completed background jobs before prompting
        check_background_jobs();

        // Step 2: Display prompt
        prompt();

        char input[SHELL_MAX_INPUT];
        
        // Step 3: Take input from the user
       if (takeinput(input) == 0) {
            // EOF (Ctrl-D) was detected
            printf("\n"); // Print a newline for a clean exit
            check_and_handle_eof(); // This function should kill jobs and exit
        }

        // Check for empty input after takeinput returns
        if(strlen(input) == 0) {
            continue; // Skip to next iteration if input is empty
        }

        // Step 4: Validate and execute the command
        int bg = 0;
        if (!is_valid_command(input, &bg)) {
            printf("Invalid Syntax!\n");
        } else {
            addtoHistory(input);
            execute_command(input, bg);
        }
    }

    return 0;
}