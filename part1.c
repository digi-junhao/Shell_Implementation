#include "s3.h"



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
    if (argsc == 0)
    {
        return;
    }

    // 2. Built-in command to exit the shell itself
    if (strcmp(args[ARG_PROGNAME], "exit") == 0)
    {
        exit(0);
    }

    // Create a child process
    int return_val = fork();
    if (return_val < 0)
    {
        // fork failed
        perror("fork");
        return;
    }
    else if (return_val == 0)
    {
        // Child process
        child(args, argsc);
    }
    else
    {
        return;
        // wait() function is not needed to reap is not needed as it is called in main.
    }

    // Parent returns to main(), ready to read another command
}
