#include "s3.h"

int command_with_redirection(char line[])
{
    /// Check each character until the end of the command
    for (int i = 0; line[i] != '\0'; i++)
    {
        if (line[i] == '>' || line[i] == '<')
        {
            return 1;
        }
    }

    /// No redirection operator was found.
    return 0;
}

/// Finds the position of a redirection operator in the argument array.
/// Returns -1 if no redirection operator is found.
int find_redirection_operator(char *args[], int argsc)
{
    for (int i = 0; i < argsc; i++)
    {
        if (strcmp(args[i], ">") == 0 ||
            strcmp(args[i], ">>") == 0 ||
            strcmp(args[i], "<") == 0)
        {
            return i;
        }
    }

    return -1;
}

///Handles commands containing one or more redirection operators
void launch_program_with_redirection(char *args[], int argsc)
{
    ///Check that a command was entered
    if (argsc == 0)
    {
        return;
    }

    ///Create a child process
    int return_val = fork();

    if (return_val < 0)
    {
        perror("fork");
        return;
    }
    else if (return_val == 0)
    {
        ///Child process: apply all redirections and execute
        child_with_multiple_redirections(args, argsc);
    }
    else
    {
        ///Parent waits for the child to finish
        wait(NULL);
    }
}

/// Redirects standard output to a file and executes the requested program.
void child_with_output_redirected(char *args[], int argsc, char *filename, int open_flags)
{
    /// Open the output file using the specified flags.
    int fd = open(filename, open_flags, 0644);

    if (fd < 0)
    {
        perror("open");
        exit(1);
    }

    /// Redirect standard output to the opened file.
    if (dup2(fd, STDOUT_FILENO) < 0)
    {
        perror("dup2");
        close(fd);
        exit(1);
    }

    /// Close the extra file descriptor.
    close(fd);

    /// Execute the requested program after redirecting its output.
    child(args, argsc);
}

/// Redirects standard input from a file and executes the requested program.
void child_with_input_redirected(char *args[], int argsc, char *filename)
{
    /// Open the input file for reading.
    int fd = open(filename, O_RDONLY);

    if (fd < 0)
    {
        perror("open");
        exit(1);
    }

    /// Redirect standard input to the opened file.
    if (dup2(fd, STDIN_FILENO) < 0)
    {
        perror("dup2");
        close(fd);
        exit(1);
    }

    /// Close the extra file descriptor.
    close(fd);

    /// Execute the requested program after redirecting its input.
    child(args, argsc);
}
