#include "s3.h"

/// Simple for now, but will be expanded in a following section
/// When an array is passed to a function, it decays into a pointer. This means it is
/// passing by reference

void construct_shell_prompt(char shell_prompt[])
{
    strcpy(shell_prompt, "[s3]$ ");
}

/// Prints a shell prompt and reads input from the user
void read_command_line(char line[])
{
    char shell_prompt[MAX_PROMPT_LEN];
    construct_shell_prompt(shell_prompt);
    printf("%s", shell_prompt);

    /// See man page of fgets(...)
    if (fgets(line, MAX_LINE, stdin) == NULL)
    {
        perror("fgets failed");
        exit(1);
    }
    ///Remove the newline character if it is present.
    int length = strlen(line);

    if (length > 0 && line[length - 1] == '\n')
    {
        line[length - 1] = '\0';
    }
}

void parse_command(char line[], char *args[], int *argsc)
{
    /// Implements simple tokenization (space delimited)
    /// Note: strtok puts '\0' (null) characters within the existing storage,
    /// to split it into logical cstrings.
    /// There is no dynamic allocation.

    /// See the man page of strtok(...)
    char *token = strtok(line, " ");
    *argsc = 0;
    while (token != NULL && *argsc < MAX_ARGS - 1)
    {
        args[(*argsc)++] = token;
        token = strtok(NULL, " ");
    }

    args[*argsc] = NULL; /// args must be null terminated
}

int command_with_redirection(char line[])
{
    ///Check each character until the end of the command
    for (int i = 0; line[i] != '\0'; i++)
    {
        if (line[i] == '>' || line[i] == '<')
        {
            return 1;
        }
    }

    ///No redirection operator was found.
    return 0;
}

///Finds the position of a redirection operator in the argument array.
///Returns -1 if no redirection operator is found.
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

///Handles commands containing input or output redirection.
///First identifies the redirection operator and the filename.
void launch_program_with_redirection(char *args[], int argsc)
{
    
    ///Find the position of the redirection operator.
    int redirection_index = find_redirection_operator(args, argsc);


    ///Check that the command, redirection operator and filename are valid.
    if (redirection_index <= 0 || redirection_index + 2 != argsc)
    {
        printf("Invalid redirection command\n");
        return;
    }

    ///Store whether the command uses input redirection.
    int input_redirection = 0; // if user wants input redirection, this variable will equal 1
    int open_flags = 0;

    ///Determine the redirection type.
    if (strcmp(args[redirection_index], "<") == 0)
    {
        input_redirection = 1;
    }
    else if (strcmp(args[redirection_index], ">>") == 0)
    {
        ///Append output to the file.
        open_flags = O_WRONLY | O_CREAT | O_APPEND;
    }
    else
    {
        ///Overwrite the contents of the file.
        open_flags = O_WRONLY | O_CREAT | O_TRUNC;
    }

    ///Store the filename before modifying the argument array.
    char *filename = args[redirection_index + 1];

    ///Remove the redirection operator and filename from the command arguments.
    args[redirection_index] = NULL;

    ///Create a child process.
    int return_val = fork();

    if (return_val < 0)
    {
        perror("fork");
        return;
    }
    else if (return_val == 0)
    {
        ///Child process: handle input or output redirection.
        if (input_redirection == 1)
        {
            ///Redirect standard input and execute the command.
            child_with_input_redirected(args, redirection_index, filename);
        }
        else
        {
            ///Redirect standard output and execute the command.
            child_with_output_redirected(args, redirection_index, filename, open_flags);
        }
    }
    else
    {
        ///Parent process waits for the child to finish.
        wait(NULL);
    }
}

/// Launch related functions

void child(char *args[], int argsc)
{

    // Replace the child process with the requested program
    execvp(args[ARG_PROGNAME], args);

    // Only reached if execvp fails
    perror(args[ARG_PROGNAME]);
    exit(1);
}

///Redirects standard output to a file and executes the requested program.
void child_with_output_redirected(char *args[], int argsc, char *filename, int open_flags)
{
    ///Open the output file using the specified flags.
    int fd = open(filename, open_flags, 0644);

    if (fd < 0)
    {
        perror("open");
        exit(1);
    }

    ///Redirect standard output to the opened file.
    if (dup2(fd, STDOUT_FILENO) < 0)
    {
        perror("dup2");
        close(fd);
        exit(1);
    }

    ///Close the extra file descriptor.
    close(fd);

    ///Execute the requested program after redirecting its output.
    child(args, argsc);
}

///Redirects standard input from a file and executes the requested program.
void child_with_input_redirected(char *args[], int argsc, char *filename)
{
    ///Open the input file for reading.
    int fd = open(filename, O_RDONLY);

    if (fd < 0)
    {
        perror("open");
        exit(1);
    }

    ///Redirect standard input to the opened file.
    if (dup2(fd, STDIN_FILENO) < 0)
    {
        perror("dup2");
        close(fd);
        exit(1);
    }

    ///Close the extra file descriptor.
    close(fd);

    ///Execute the requested program after redirecting its input.
    child(args, argsc);
}

void launch_program(char *args[], int argsc)
{
      // 1. Empty input: nothing to execute
    if (argsc == 0) {
        return;
    }

    // 2. Built-in command: exit the shell itself
    if (strcmp(args[ARG_PROGNAME], "exit") == 0) {
        exit(0);
    }
    // Create a child process
    int return_val = fork();

    if (return_val < 0)
    {
        // fork failed
        perror("fork");
        exit(1);
    }
    else if (return_val == 0)
    {
        // Child process
        child(args, argsc);

    }
    else
    {
        // Parent process
        //printf("You are currently in parent process with %d\n", return_val);
        // This reaps child and returns information about reaped child
        return_val = wait(NULL);
    }

    // Parent returns to main(), ready to read another command
}
