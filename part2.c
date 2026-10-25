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

/// Handles commands containing input or output redirection.
/// First identifies the redirection operator and the filename.
void launch_program_with_redirection(char *args[], int argsc)
{

    /// Find the position of the redirection operator.
    int redirection_index = find_redirection_operator(args, argsc);

    /// Check that the command, redirection operator and filename are valid.
    if (redirection_index <= 0 || redirection_index + 2 != argsc)
    {
        printf("Invalid redirection command\n");
        return;
    }

    /// Stores whether the command uses input redirection.
    int input_redirection = 0; // if user wants input redirection, this variable will equal 1
    int open_flags = 0;

    /// Determine the redirection type.
    if (strcmp(args[redirection_index], "<") == 0)
    {
        input_redirection = 1;
    }
    else if (strcmp(args[redirection_index], ">>") == 0)
    {
        /// Append output to the file.
        open_flags = O_WRONLY | O_CREAT | O_APPEND;
    }
    else
    {
        /// Overwrite the contents of the file.
        open_flags = O_WRONLY | O_CREAT | O_TRUNC;
    }

    /// Store the filename before modifying the argument array.
    char *filename = args[redirection_index + 1];

    /// Remove the redirection operator and filename from the command arguments.
    args[redirection_index] = NULL;

    /// Create a child process.
    int return_val = fork();

    if (return_val < 0)
    {
        perror("fork");
        return;
    }
    else if (return_val == 0)
    {
        /// Child process: handle input or output redirection.
        if (input_redirection == 1)
        {
            /// Redirect standard input and execute the command.
            child_with_input_redirected(args, redirection_index, filename);
        }
        else
        {
            /// Redirect standard output and execute the command.
            child_with_output_redirected(args, redirection_index, filename, open_flags);
        }
    }
    else
    {
        /// Parent process waits for the child to finish.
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
