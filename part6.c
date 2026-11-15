#include "s3.h"

///Executes a command line, handling batches and single commands
void execute_command_line(char line[], char lwd[])
{
    ///Part 5: Batched commands
    if (command_with_batches(line))
    {
        run_batch_commands(line, lwd);
    }

    ///Parts 1-4: Single commands
    else
    {
        execute_single_command(line, lwd);
    }
}

///Returns 1 if the command is enclosed in parentheses
int is_subshell(char line[])
{
    int start = 0;

    ///Skip spaces before the command
    while (line[start] == ' ' || line[start] == '\t')
    {
        start++;
    }

    ///The command must start with '('
    if (line[start] != '(')
    {
        return 0;
    }

    ///Find the last character, ignoring trailing spaces
    int end = strlen(line) - 1;

    while (end > start && (line[end] == ' ' || line[end] == '\t'))
    {
        end--;
    }

    ///The command must end with ')'
    if (line[end] != ')')
    {
        return 0;
    }

    ///Nested subshells are not supported
    for (int i = start + 1; i < end; i++)
    {
        if (line[i] == '(' || line[i] == ')')
        {
            return 0;
        }
    }

    return 1;
}

///Creates a subshell to execute commands inside parentheses
void run_subshell(char line[])
{
    int start = 0;

    ///Skip leading spaces
    while (line[start] == ' ' || line[start] == '\t')
    {
        start++;
    }

    ///Find the closing parenthesis
    int end = strlen(line) - 1;

    while (end > start && (line[end] == ' ' || line[end] == '\t'))
    {
        end--;
    }

    ///Remove the closing parenthesis
    line[end] = '\0';

    ///The commands begin after the opening parenthesis
    char *command = &line[start + 1];

    ///Create a child process
    int return_val = fork();

    if (return_val < 0)
    {
        perror("fork");
        return;
    }
    else if (return_val == 0)
    {
        ///Run a new instance of our shell
        char *args[] = {"s3", "-c", command, NULL};

        execvp("/proc/self/exe", args);

        ///Only reached if execvp fails
        perror("execvp");
        exit(1);
    }

    ///Parent waits for the subshell to finish
    wait(NULL);
}