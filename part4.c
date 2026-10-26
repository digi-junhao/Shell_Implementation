#include "s3.h"

///Returns 1 if the line contains '|', otherwise 0
int command_with_pipes(char line[])
{
    for (int i = 0; line[i] != '\0'; i++)
    {
        if (line[i] == '|')
        {
            return 1;
        }
    }

    return 0;
}

///Splits the line at each '|' into separate commands
///Returns the number of commands, or 0 if a command is missing (e.g. "ls |")
int split_pipe_commands(char line[], char *commands[])
{
    ///Count the pipes, there should be one more command than pipes
    int pipe_count = 0;
    for (int i = 0; line[i] != '\0'; i++)
    {
        if (line[i] == '|')
        {
            pipe_count++;
        }
    }

    int command_count = 0;
    char *command = strtok(line, "|");
    while (command != NULL && command_count < MAX_COMMANDS)
    {
        commands[command_count++] = command;
        command = strtok(NULL, "|");
    }

    if (command_count != pipe_count + 1)
    {
        fprintf(stderr, "Invalid pipeline\n");
        return 0;
    }

    ///A command made only of spaces is also missing
    for (int i = 0; i < command_count; i++)
    {
        int j = 0;
        while (commands[i][j] == ' ')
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

///Starts every command in the pipeline, connected by pipes
///Returns the number of children started, so main can reap them
int launch_program_with_pipes(char *commands[], int command_count)
{
    char *args[MAX_ARGS];
    int argsc;

    ///One pipe between each pair of neighbouring commands
    int pipes[MAX_COMMANDS][2];
    int pipe_count = command_count - 1;

    ///The shell creates all the pipes before forking, so every child inherits them
    for (int i = 0; i < pipe_count; i++)
    {
        if (pipe(pipes[i]) < 0)
        {
            perror("pipe");
            close_pipes(pipes, i);
            return 0;
        }
    }

    int children_started = 0;

    for (int i = 0; i < command_count; i++)
    {
        int return_val = fork();

        if (return_val < 0)
        {
            perror("fork");
            break;
        }
        else if (return_val == 0)
        {
            ///Every command except the first reads from the pipe before it
            if (i > 0)
            {
                dup2(pipes[i - 1][0], STDIN_FILENO);
            }

            ///Every command except the last writes into the pipe after it
            if (i < command_count - 1)
            {
                dup2(pipes[i][1], STDOUT_FILENO);
            }

            ///The pipes are now reached through stdin and stdout, so close the originals
            close_pipes(pipes, pipe_count);

            parse_command(commands[i], args, &argsc);
            child_with_redirection(args, argsc);
        }

        children_started++;
    }

    ///The shell does not use the pipes itself, so it closes all of them
    close_pipes(pipes, pipe_count);

    return children_started;
}