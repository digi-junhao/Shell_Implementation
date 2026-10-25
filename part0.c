#include "s3.h"

//shell prompt contruction
void construct_shell_prompt(char shell_prompt[], char lwd[])
{
    // Get the current working directory.
    if (getcwd(lwd, MAX_PROMPT_LEN - 6) == NULL)
    {
        perror("getcwd");
        snprintf(shell_prompt, MAX_PROMPT_LEN, "[s3]$ ");
        return;
    }

    // Construct the prompt using the current directory.
    snprintf(shell_prompt, MAX_PROMPT_LEN, "[%s s3]$ ", lwd);
}


/* Function has been updated for part 3. It will print shell 
prompt as before but will also print current working directors.
Reads input as before*/

void read_command_line(char line[], char lwd[])
{
    char shell_prompt[MAX_PROMPT_LEN];

    construct_shell_prompt(shell_prompt, lwd);
    printf("%s", shell_prompt);
    fflush(stdout);

    if (fgets(line, MAX_LINE, stdin) == NULL)
    {
        // Exit cleanly if the input stream has ended.
        if (feof(stdin))
        {
            exit(0);
        }

        perror("fgets failed");
        exit(1);
    }

    // Remove the newline character if present.
    int length = strlen(line);

    if (length > 0 && line[length - 1] == '\n')
    {
        line[length - 1] = '\0';
    }
}

void parse_command(char line[], char *args[], int *argsc)
{
    // Split the command into space-delimited arguments.
    char *token = strtok(line, " ");
    *argsc = 0;

    while (token != NULL && *argsc < MAX_ARGS - 1)
    {
        args[(*argsc)++] = token;
        token = strtok(NULL, " ");
    }

    // The argument array must end with NULL.
    args[*argsc] = NULL;
}

