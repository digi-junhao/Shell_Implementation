#include "s3.h"

/// Simple for now, but will be expanded in a following section
/// When an array is passed to a function, it decays into a pointer. This means it is
/// passing by reference

void construct_shell_prompt(char shell_prompt[])
{
    strcpy(shell_prompt, "[s3]$ ");
}

/// Prints a shell prompt and reads input from the user
void read_command_line(char line[])
{
    char shell_prompt[MAX_PROMPT_LEN];
    construct_shell_prompt(shell_prompt);
    printf("%s", shell_prompt);

    /// See man page of fgets(...)
    if (fgets(line, MAX_LINE, stdin) == NULL)
    {
        perror("fgets failed");
        exit(1);
    }
    /// Remove newline (enter)
    line[strlen(line) - 1] = '\0';
}

void parse_command(char line[], char *args[], int *argsc)
{
    /// Implements simple tokenization (space delimited)
    /// Note: strtok puts '\0' (null) characters within the existing storage,
    /// to split it into logical cstrings.
    /// There is no dynamic allocation.

    /// See the man page of strtok(...)
    char *token = strtok(line, " ");
    *argsc = 0;
    while (token != NULL && *argsc < MAX_ARGS - 1)
    {
        args[(*argsc)++] = token;
        token = strtok(NULL, " ");
    }

    args[*argsc] = NULL; /// args must be null terminated
}

/// Launch related functions

void child(char *args[], int argsc)
{

    // Replace the child process with the requested program
    execvp(args[ARG_PROGNAME], args);

    // Only reached if execvp fails
    perror(args[ARG_PROGNAME]);
    exit(1);
}

void launch_program(char *args[], int argsc)
{
      // 1. Empty input: nothing to execute
    if (argsc == 0) {
        return;
    }

    // 2. Built-in command: exit the shell itself
    if (strcmp(args[ARG_PROGNAME], "exit") == 0) {
        exit(0);
    }
    // Create a child process
    int return_val = fork();

    if (return_val < 0)
    {
        // fork failed
        perror("fork");
        exit(1);
    }
    else if (return_val == 0)
    {
        // Child process
        child(args, argsc);

    }
    else
    {
        // Parent process
        //printf("You are currently in parent process with %d\n", return_val);
        // This reaps child and returns information about reaped child
        return_val = wait(NULL);
    }

    // Parent returns to main(), which calls reap()
}
