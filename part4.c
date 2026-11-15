#include "s3.h"

///Returns 1 if the line contains a pipe outside a subshell
int command_with_pipes(char line[])
{
    int depth = 0;

    for (int i = 0; line[i] != '\0'; i++)
    {
        if (line[i] == '(')
        {
            depth++;
        }
        else if (line[i] == ')')
        {
            depth--;
        }
        else if (line[i] == '|' && depth == 0)
        {
            return 1;
        }
    }

    return 0;
}

///Splits commands at pipes outside subshells
///Uses a stack to handle nested parentheses
int split_pipe_commands(char line[], char *commands[])
{
    int command_count = 1;
    char stack[MAX_LINE];
    int top = -1;

    commands[0] = line;

    for (int i = 0; line[i] != '\0'; i++)
    {
        if (line[i] == '(')
        {
            ///Push the opening parenthesis onto the stack
            if (top + 1 >= MAX_LINE)
            {
                fprintf(stderr, "Too many nested parentheses\n");
                return 0;
            }

            top++;
            stack[top] = '(';
        }
        else if (line[i] == ')')
        {
            ///Check for a matching opening parenthesis
            if (top == -1 || stack[top] != '(')
            {
                fprintf(stderr, "Invalid parentheses\n");
                return 0;
            }

            ///Pop the matching opening parenthesis
            top--;
        }
        else if (line[i] == '|' && top == -1)
        {
            ///Only split when outside all subshells
            if (command_count >= MAX_COMMANDS)
            {
                fprintf(stderr, "Too many piped commands\n");
                return 0;
            }

            line[i] = '\0';

            commands[command_count] = &line[i + 1];
            command_count++;
        }
    }

    ///Check that all parentheses are matched
    if (top != -1)
    {
        fprintf(stderr, "Invalid parentheses\n");
        return 0;
    }

    ///Check for empty commands
    for (int i = 0; i < command_count; i++)
    {
        int j = 0;

        while (commands[i][j] == ' ' || commands[i][j] == '\t')
        {
            j++;
        }

        if (commands[i][j] == '\0')
        {
            fprintf(stderr, "Invalid pipeline\n");
            return 0;
        }
    }

    return command_count;
}

///Runs one pipeline command in the child, applying any file redirection
///Reuses the Task 2 child functions
void child_with_redirection(char *args[], int argsc)
{
    int redirection_index = find_redirection_operator(args, argsc);

    ///If there is no redirection, run the command as normal
    if (redirection_index == -1)
    {
        child(args, argsc);
    }

    if (redirection_index == 0 || redirection_index + 2 != argsc)
    {
        fprintf(stderr, "Invalid redirection command\n");
        exit(1);
    }

    char *symbol = args[redirection_index];
    char *filename = args[redirection_index + 1];

    ///Remove the operator and filename from the arguments
    args[redirection_index] = NULL;

    if (strcmp(symbol, "<") == 0)
    {
        child_with_input_redirected(args, redirection_index, filename);
    }
    else if (strcmp(symbol, ">>") == 0)
    {
        child_with_output_redirected(args, redirection_index, filename, O_WRONLY | O_CREAT | O_APPEND);
    }
    else
    {
        child_with_output_redirected(args, redirection_index, filename, O_WRONLY | O_CREAT | O_TRUNC);
    }
}

///Closes both ends of every pipe
void close_pipes(int pipes[][2], int pipe_count)
{
    for (int i = 0; i < pipe_count; i++)
    {
        close(pipes[i][0]);
        close(pipes[i][1]);
    }
}

///This function will create a child process for every command in the pipeline, connected by pipes 
///Returns the number of children started, so main can reap them
int launch_program_with_pipes(char *commands[], int command_count)
{
    char *args[MAX_ARGS];
    int argsc;

    ///This creates an array with each index being an array to store the read and write
    ///address of the pipe
    int pipes[MAX_COMMANDS][2];
    ///condition must be true as discussed before
    int pipe_count = command_count - 1;

    ///The shell creates all the pipes before the fork() function, so every child inherits them.
    ///This is the technique used in lectures.

    for (int i = 0; i < pipe_count; i++)
    {
        if (pipe(pipes[i]) < 0)
        {
            perror("pipe");
            close_pipes(pipes, i);
            return 0;
        }
    }

    ///The number of child processes needed is the same as the command count
    int children_started = 0;
    for (int i = 0; i < command_count; i++)
    {
        int return_val = fork();

        if (return_val < 0)
        {
            perror("fork");
            break;
        }

        //only child created will enter this line as return_val = 0
        else if (return_val == 0)
        {
            ///Every command except the first reads from the pipe before it
            if (i > 0)
            {
                //the minues 1 allows you to read form the previous pipe
                dup2(pipes[i - 1][0], STDIN_FILENO);
            }

            ///Every command except the last writes into the pipe after it
            if (i < command_count - 1)
            {
                //then you write to the other pipe as there is no i - 1
                dup2(pipes[i][1], STDOUT_FILENO);
            }

            ///The pipes are now reached through stdin and stdout, so close the originals
            close_pipes(pipes, pipe_count);

            ///Part 6: Execute a subshell inside the pipeline
            if (is_subshell(commands[i]))
            {
                run_subshell(commands[i]);
                exit(0);
            }

            ///Otherwise execute the command normally
            parse_command(commands[i], args, &argsc);
            child_with_redirection(args, argsc);
        }

        //parent will enter here as return_val is the childs's pid and is greater than 0
        children_started++;
    }

    ///The shell does not use the pipes itself, so it closes all of them
    close_pipes(pipes, pipe_count);

    return children_started;
}