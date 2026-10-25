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

    // 2. Built-in command: exit the shell itself. If the arguement is exit it will return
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
        // Parent process
        // printf("You are currently in parent process with %d\n", return_val);
        // This reaps child and returns information about reaped child
        return_val = wait(NULL);
    }

    // Parent returns to main(), ready to read another command
}
