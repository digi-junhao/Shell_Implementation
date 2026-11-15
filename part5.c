#include "s3.h"

///Returns 1 if the line contains a semicolon outside a subshell
int command_with_batches(char line[])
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
        else if (line[i] == ';' && depth == 0)
        {
            return 1;
        }
    }

    return 0;
}

///Splits the line at semicolons outside subshells
///Returns the number of commands, or 0 if the batch is invalid
int split_batch_commands(char line[], char *commands[])
{
    int command_count = 1;
    int depth = 0;

    commands[0] = line;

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
        else if (line[i] == ';' && depth == 0)
        {
            if (command_count >= MAX_COMMANDS)
            {
                fprintf(stderr, "Too many batched commands\n");
                return 0;
            }

            ///Replace the semicolon with the end of a string
            line[i] = '\0';

            ///The next command begins after the semicolon
            commands[command_count] = &line[i + 1];
            command_count++;
        }
    }

    ///Check for unmatched parentheses
    if (depth != 0)
    {
        fprintf(stderr, "Invalid parentheses\n");
        return 0;
    }

    ///Check that none of the commands are empty
    for (int i = 0; i < command_count; i++)
    {
        int j = 0;

        while (commands[i][j] == ' ' || commands[i][j] == '\t')
        {
            j++;
        }

        if (commands[i][j] == '\0')
        {
            fprintf(stderr, "Invalid batch\n");
            return 0;
        }
    }

    return command_count;
}

///Executes a single command using the existing Parts 1-4 functions
void execute_single_command(char line[], char lwd[])
{
    char *args[MAX_ARGS];
    int argsc;
    char *commands[MAX_COMMANDS];

    ///Part 6: Subshells
    if (is_subshell(line))
    {
        run_subshell(line);
    }

    ///Part 3: Change directory
    else if (is_cd(line))
    {
        parse_command(line, args, &argsc);
        run_cd(args, argsc, lwd);
    }

    ///Part 4: Pipes
    else if (command_with_pipes(line))
    {
        int command_count = split_pipe_commands(line, commands);

        if (command_count == 0)
        {
            return;
        }

        int children_started = launch_program_with_pipes(commands, command_count);

        for (int i = 0; i < children_started; i++)
        {
            reap();
        }
    }

    ///Part 2: Redirection
    else if (command_with_redirection(line))
    {
        parse_command(line, args, &argsc);
        launch_program_with_redirection(args, argsc);
        reap();
    }

    ///Part 1: Basic command
    else
    {
        parse_command(line, args, &argsc);
        launch_program(args, argsc);
        reap();
    }
}

///Executes each command in a batch sequentially
void run_batch_commands(char line[], char lwd[])
{
    char *commands[MAX_COMMANDS];

    ///Split the input into separate commands
    int command_count = split_batch_commands(line, commands);

    ///Stop if the batch is invalid
    if (command_count == 0)
    {
        return;
    }

    ///Execute each command in order
    for (int i = 0; i < command_count; i++)
    {
        execute_single_command(commands[i], lwd);
    }
}