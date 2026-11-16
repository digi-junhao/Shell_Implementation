#include "s3.h"

///Applies multiple file redirections before executing a command
void child_with_multiple_redirections(char *args[], int argsc)
{
        ///Check that the command starts with a program name
    if (argsc == 0 ||
        strcmp(args[0], "<") == 0 ||
        strcmp(args[0], ">") == 0 ||
        strcmp(args[0], ">>") == 0)
    {
        fprintf(stderr, "Invalid redirection command\n");
        exit(1);
    }

    ///Validate all redirection operators before opening files
    for (int i = 0; i < argsc; i++)
    {
        if (strcmp(args[i], "<") == 0 ||
            strcmp(args[i], ">") == 0 ||
            strcmp(args[i], ">>") == 0)
        {
            ///A redirection operator must be followed by a filename
            if (i + 1 >= argsc ||
                strcmp(args[i + 1], "<") == 0 ||
                strcmp(args[i + 1], ">") == 0 ||
                strcmp(args[i + 1], ">>") == 0)
            {
                fprintf(stderr, "Invalid redirection command\n");
                exit(1);
            }

            ///Skip the filename
            i++;
        }
    }

    char *command_args[MAX_ARGS];
    int command_argsc = 0;

    for (int i = 0; i < argsc; i++)
    {
        ///Check whether the argument is a redirection operator
        if (strcmp(args[i], "<") == 0 ||
            strcmp(args[i], ">") == 0 ||
            strcmp(args[i], ">>") == 0)
        {
            ///Each operator must be followed by a filename
            if (i + 1 >= argsc)
            {
                fprintf(stderr, "Invalid redirection command\n");
                exit(1);
            }

            char *filename = args[i + 1];
            int fd;
            int target_fd;

            ///Input redirection
            if (strcmp(args[i], "<") == 0)
            {
                fd = open(filename, O_RDONLY);
                target_fd = STDIN_FILENO;
            }

            ///Append output redirection
            else if (strcmp(args[i], ">>") == 0)
            {
                fd = open(filename, O_WRONLY | O_CREAT | O_APPEND, 0644);
                target_fd = STDOUT_FILENO;
            }

            ///Overwrite output redirection
            else
            {
                fd = open(filename, O_WRONLY | O_CREAT | O_TRUNC, 0644);
                target_fd = STDOUT_FILENO;
            }

            if (fd < 0)
            {
                perror(filename);
                exit(1);
            }

            ///Redirect standard input or output
            if (dup2(fd, target_fd) < 0)
            {
                perror("dup2");
                close(fd);
                exit(1);
            }

            close(fd);

            ///Skip the filename
            i++;
        }
        else
        {
            ///Keep ordinary command arguments
            command_args[command_argsc] = args[i];
            command_argsc++;
        }
    }

    ///Terminate the argument array
    command_args[command_argsc] = NULL;

    if (command_argsc == 0)
    {
        fprintf(stderr, "Invalid redirection command\n");
        exit(1);
    }

    ///Execute the command after applying all redirections
    child(command_args, command_argsc);
}

///Returns 1 if an argument contains a wildcard
///Returns 0 otherwise
int contains_wildcard(char word[])
{
    for (int i = 0; word[i] != '\0'; i++)
    {
        if (word[i] == '*' || word[i] == '?')
        {
            return 1;
        }
    }

    return 0;
}

///Expands wildcard arguments and executes the command
void child_with_globbing(char *args[], int argsc)
{
    char *expanded_args[MAX_ARGS];
    int expanded_count = 0;

    ///Stores filenames found using glob()
    glob_t matches = {0};
    int glob_used = 0;

    ///Keep the command name unchanged
    expanded_args[expanded_count] = args[0];
    expanded_count++;

    ///Check each argument for wildcard characters
    for (int i = 1; i < argsc; i++)
    {
        if (contains_wildcard(args[i]))
        {
            ///Remember how many matches we already have
            size_t previous_count = glob_used ? matches.gl_pathc : 0;

            ///Append matches from additional wildcard arguments
            int flags = GLOB_NOCHECK;

            if (glob_used)
            {
                flags = flags | GLOB_APPEND;
            }

            ///Find matching filenames
            if (glob(args[i], flags, NULL, &matches) != 0)
            {
                fprintf(stderr, "Globbing failed\n");

                if (glob_used)
                {
                    globfree(&matches);
                }

                exit(1);
            }

            glob_used = 1;

            ///Add matching filenames to the argument array
            for (size_t j = previous_count; j < matches.gl_pathc; j++)
            {
                if (expanded_count >= MAX_ARGS - 1)
                {
                    fprintf(stderr, "Too many arguments\n");
                    globfree(&matches);
                    exit(1);
                }

                expanded_args[expanded_count] = matches.gl_pathv[j];
                expanded_count++;
            }
        }
        else
        {
            ///Keep arguments without wildcards unchanged
            if (expanded_count >= MAX_ARGS - 1)
            {
                fprintf(stderr, "Too many arguments\n");

                if (glob_used)
                {
                    globfree(&matches);
                }

                exit(1);
            }

            expanded_args[expanded_count] = args[i];
            expanded_count++;
        }
    }

    ///Terminate the argument array
    expanded_args[expanded_count] = NULL;

    ///Execute the program with the expanded arguments
    execvp(expanded_args[0], expanded_args);

    ///Only reached if execvp fails
    perror(expanded_args[0]);

    if (glob_used)
    {
        globfree(&matches);
    }

    exit(1);
}

///Finds the closing parenthesis of a subshell
///Returns its position, or -1 if no matching parenthesis is found
int find_subshell_end(char line[])
{
    int start = 0;

    ///Skip leading spaces
    while (line[start] == ' ' || line[start] == '\t')
    {
        start++;
    }

    ///The command must begin with an opening parenthesis
    if (line[start] != '(')
    {
        return -1;
    }

    ///Stack stores positions of opening parentheses
    int stack[MAX_LINE];
    int top = -1;

    for (int i = start; line[i] != '\0'; i++)
    {
        if (line[i] == '(')
        {
            ///Push opening parenthesis
            if (top + 1 >= MAX_LINE)
            {
                return -1;
            }

            top++;
            stack[top] = i;
        }
        else if (line[i] == ')')
        {
            ///Check for a matching opening parenthesis
            if (top == -1)
            {
                return -1;
            }

            ///Pop matching opening parenthesis
            int opening_position = stack[top];
            top--;

            ///Found the end of the outer subshell
            if (opening_position == start)
            {
                return i;
            }
        }
    }

    return -1;
}

///Executes a subshell with input or output redirection
void run_subshell_with_redirection(char line[])
{
    ///Find the closing parenthesis of the subshell
    int end = find_subshell_end(line);

    if (end == -1)
    {
        return;
    }

    ///Separate the subshell command from its redirections
    char *redirections = &line[end + 1];
    line[end] = '\0';

    ///Skip leading spaces and the opening parenthesis
    char *command = line;

    while (*command == ' ' || *command == '\t')
    {
        command++;
    }

    command++;

    ///Parse the redirection arguments
    char *redirection_args[MAX_ARGS];
    int redirection_argsc;

    parse_command(redirections, redirection_args, &redirection_argsc);

    ///Check that the suffix contains only redirection pairs
    for (int i = 0; i < redirection_argsc; i += 2)
    {
        if ((strcmp(redirection_args[i], "<") != 0 &&
             strcmp(redirection_args[i], ">") != 0 &&
             strcmp(redirection_args[i], ">>") != 0) ||
            i + 1 >= redirection_argsc)
        {
            fprintf(stderr, "Invalid subshell redirection\n");
            return;
        }
    }

    ///Reserve three arguments for the shell executable
    if (redirection_argsc + 3 >= MAX_ARGS)
    {
        fprintf(stderr, "Too many arguments\n");
        return;
    }

    char *args[MAX_ARGS];

    ///Execute the subshell using the existing -c option
    args[0] = "/proc/self/exe";
    args[1] = "-c";
    args[2] = command;

    ///Add the redirection arguments
    for (int i = 0; i < redirection_argsc; i++)
    {
        args[i + 3] = redirection_args[i];
    }

    args[redirection_argsc + 3] = NULL;

    ///Reuse Part 8's combined redirection implementation
    launch_program_with_redirection(args, redirection_argsc + 3);
}