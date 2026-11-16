#ifndef _S3_H_
#define _S3_H_
#include <glob.h>

/// See reference for what these libraries provide
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <sys/wait.h>

/// Constants for array sizes, defined for clarity and code readability
#define MAX_LINE 1024
#define MAX_ARGS 128
#define MAX_PROMPT_LEN 256
#define MAX_COMMANDS 64

/// Enum for readable argument indices (use where required)
enum ArgIndex
{
    ARG_PROGNAME,
    ARG_1,
    ARG_2,
    ARG_3,
};

/// With inline functions, the compiler replaces the function call
/// with the actual function code;
/// inline improves speed and readability; meant for short functions (a few lines).
/// the static here avoids linker errors from multiple definitions (needed with inline).
static inline void reap()
{
    wait(NULL);
}

/// Shell I/O and related functions
/// Updated read_command_line
void read_command_line(char line[]);
void construct_shell_prompt(char shell_out[]);
void parse_command(char line[], char *args[], int *argsc);

/// Checks whether a command contains an input or output redirection operator.
/// Returns 1 if '>' or '<' is found, otherwise returns 0.
int command_with_redirection(char line[]);

/// Launches a command with input or output redirection.
/// Handles the redirection before executing the requested program.
void launch_program_with_redirection(char *args[], int argsc);

/// Child functions (add more as appropriate)
void child(char *args[], int argsc);

/// Redirects the child's standard output to a file before executing the command.
void child_with_output_redirected(char *args[], int argsc, char *filename, int open_flags);

/// Redirects the child's standard input to a file before executing the command.
void child_with_input_redirected(char *args[], int argsc, char *filename);

/// Program launching functions (add more as appropriate)
void launch_program(char *args[], int argsc);

/// Finds the position of a redirection operator in the argument array.
/// Returns the index if found, otherwise returns -1.
int find_redirection_operator(char *args[], int argsc);

void run_cd(char *args[], int argsc, char lwd[]);

int is_cd(char line[]);

void init_lwd(char lwd[]);


int command_with_pipes(char line[]);

int split_pipe_commands(char line[], char *commands[]);

void close_pipes(int pipes[][2], int pipe_count);

int launch_program_with_pipes(char *commands[], int command_count);

void child_with_redirection(char *args[], int argsc);

int command_with_batches(char line[]);

int split_batch_commands(char line[], char *commands[]);

void execute_single_command(char line[], char lwd[]);

void run_batch_commands(char line[], char lwd[]);

void execute_command_line(char line[], char lwd[]);

int is_subshell(char line[]);

void run_subshell(char line[]);

int valid_parentheses(char line[]);

void child_with_multiple_redirections(char *args[], int argsc);

int contains_wildcard(char word[]);

void child_with_globbing(char *args[], int argsc);

int find_subshell_end(char line[]);

void run_subshell_with_redirection(char line[]);

#endif