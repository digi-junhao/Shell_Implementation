#include "s3.h"

///Applies multiple file redirections before executing a command
void child_with_multiple_redirections(char *args[], int argsc)
{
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