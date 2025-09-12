#include "headers.h"

#define MAX_HISTORY 15
char shellpath[SHELL_MAX_INPUT];
char lastcommand[SHELL_MAX_INPUT];
char historyfile[SHELL_MAX_INPUT] = ".shell_history";



void addtoHistory(const char *command)
{
    if (strcmp(command, lastcommand) == 0)
    {
        return;
    }

    char history[MAX_HISTORY][SHELL_MAX_INPUT];
    int count = 0;

    // Check for "log" command to prevent it from being added to history
    if (strstr(command, "log") != NULL)
    {
        return;
    }

    FILE *fp = fopen(historyfile, "r");
    if (fp != NULL)
    {
        while (fgets(history[count], SHELL_MAX_INPUT, fp) != NULL && count < MAX_HISTORY)
        {
            count++;
        }
        fclose(fp);
    }

    // Handle history size limit
    if (count == MAX_HISTORY)
    {
        for (int i = 0; i < MAX_HISTORY - 1; i++)
        {
            strcpy(history[i], history[i + 1]);
        }
        count--;
    }

    // Copy the new command and ensure it's null-terminated
    strncpy(history[count], command, SHELL_MAX_INPUT - 1);
    history[count][SHELL_MAX_INPUT - 1] = '\0';
    
    // Check if the command already has a newline, if not, add one
    int len = strlen(history[count]);
    if (len > 0 && history[count][len-1] != '\n') {
        if (len + 1 < SHELL_MAX_INPUT) {
            history[count][len] = '\n';
            history[count][len+1] = '\0';
        }
    }
    
    count++;

    // Write all commands back to the history file
    fp = fopen(historyfile, "w");
    if (fp == NULL)
    {
        perror("Error in writing to history file");
        return;
    }
    for (int i = 0; i < count; i++)
    {
        fprintf(fp, "%s", history[i]);
    }
    fclose(fp);
    strcpy(lastcommand, command);
}

void clearHistory()
{
    FILE *fp = fopen(historyfile, "w");
    if (fp == NULL)
    {
        perror("Error in clearing history");
        return;
    }
    fclose(fp);
}

void myhistory(int argCount, char **args)
{
    if (argCount == 0)
    {
        FILE *fp = fopen(historyfile, "r");
        if (fp == NULL)
        {
            printf("No commands in history\n");
            return;
        }
        char *line = NULL;
        size_t len = 0;
        while (getline(&line, &len, fp) != -1)
        {
            printf("%s", line);
        }
        fclose(fp);
    }

    else if (argCount == 1 && strcmp(args[0], "purge") == 0)
    {
        clearHistory();
    }

    else if (argCount > 0 && strcmp(args[0], "execute") == 0)
    {
        char *command = malloc(sizeof(char) * SHELL_MAX_INPUT);
        char *function;

        FILE *fp = fopen(historyfile, "r");
        if (fp == NULL)
        {
            printf("No commands in history\n");
            return;
        }
        else
        {
            if (argCount < 2)
            {
                printf("No command number given\n");
                return;
            }
            else
            {
                int commandNumber = atoi(args[1]);
                int count = 0;
                char history[MAX_HISTORY][SHELL_MAX_INPUT];

                while (fgets(history[count], SHELL_MAX_INPUT, fp) != NULL && count < MAX_HISTORY)
                {
                    count++;
                }

                if (commandNumber >= count)
                {
                    printf("Invalid command number\n");
                    return;
                }
                else
                {
                    strcpy(command, history[count - commandNumber]);
                    execute_single_command(command);
                    return;
                }
                printf("Invalid command number\n");
            }
        }
        fclose(fp);
    }
    else
    {
        printf("Invalid arguments\n");
    }
}