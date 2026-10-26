#include "s3.h"

///This function build the current working directory and outputs it to the terminal
///lwd holds the previous directory and must not be overwritten here.
void construct_shell_prompt(char shell_out[])
{
    char cwd[MAX_PROMPT_LEN - 6];

    if (getcwd(cwd, MAX_PROMPT_LEN - 6) == NULL)
    {
        perror("getcwd");
        strcpy(shell_out, "[]s3$ ");
        return;
    }

    snprintf(shell_out, MAX_PROMPT_LEN, "[%s]s3$ ", cwd);
}

///Prints the prompt and reads one line of input.
///lwd is kept as a parameter because the provided main passes it.
void read_command_line(char line[])
{
    char shell_out[MAX_PROMPT_LEN];

    construct_shell_prompt(shell_out);
    printf("%s", shell_out);
    //new function is added to force any text waiting in the output buffer to be displayed on terminal
    fflush(stdout);

    if (fgets(line, MAX_LINE, stdin) == NULL)
    {
        ///Additional feature added
        if (feof(stdin))
        {
            printf("\n");
            exit(0);
        }

        perror("fgets failed");
        exit(1);
    }

    ///Remove the newline character if present.
    int length = strlen(line);

    if (length > 0 && line[length - 1] == '\n')
    {
        line[length - 1] = '\0';
    }
}


void parse_command(char line[], char *args[], int *argsc)
{
    ///Implements simple tokenization (space delimited)
    ///Note: strtok puts '\0' (null) characters within the existing storage, 
    ///to split it into logical cstrings.
    ///There is no dynamic allocation.

    ///See the man page of strtok(...)
    char *token = strtok(line, " ");
    *argsc = 0;
    while (token != NULL && *argsc < MAX_ARGS - 1)
    {
        args[(*argsc)++] = token;
        token = strtok(NULL, " ");
    }
    args[*argsc] = NULL;
}