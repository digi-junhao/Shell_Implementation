#include "s3.h"

///Executes a command line, handling batches and single commands
void execute_command_line(char line[], char lwd[])
{
    ///Part 7: Validate matching parentheses
    if (!valid_parentheses(line))
    {
        fprintf(stderr, "Invalid parentheses\n");
        return;
    }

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

///Returns 1 if the command is enclosed in matching parentheses
///Uses a stack to support nested subshells
int is_subshell(char line[])
{
    int start = 0;

    ///Skip leading spaces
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

    ///Stack stores the positions of unmatched opening parentheses
    int stack[MAX_LINE];
    int top = -1;

    for (int i = start; i <= end; i++)
    {
        if (line[i] == '(')
        {
            ///Push the opening parenthesis onto the stack
            if (top + 1 >= MAX_LINE)
            {
                return 0;
            }

            top++;
            stack[top] = i;
        }
        else if (line[i] == ')')
        {
            ///There must be an opening parenthesis to match
            if (top == -1)
            {
                return 0;
            }

            ///Pop the matching opening parenthesis
            int opening_position = stack[top];
            top--;

            ///The outer parentheses must enclose the whole command
            if (top == -1 &&
                (opening_position != start || i != end))
            {
                return 0;
            }
        }
    }

    ///The stack must be empty if all parentheses are matched
    return top == -1;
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

