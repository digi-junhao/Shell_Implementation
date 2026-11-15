#include "s3.h"

int main(int argc, char *argv[])
{
    ///Stores the command line input
    char line[MAX_LINE];

    ///Stores the previous working directory
    char lwd[MAX_PROMPT_LEN - 6];

    ///Initialise the previous working directory
    init_lwd(lwd);

    ///Execute a command passed through argv
    if (argc == 3 && strcmp(argv[1], "-c") == 0)
    {
        ///Check that the command fits inside line
        if (strlen(argv[2]) >= MAX_LINE)
        {
            fprintf(stderr, "Command line too long\n");
            return 1;
        }

        ///Copy the command into line
        strcpy(line, argv[2]);

        execute_command_line(line, lwd);
        return 0;
    }

    ///Reject unsupported command-line arguments
    if (argc != 1)
    {
        fprintf(stderr, "Invalid shell arguments\n");
        return 1;
    }

    ///Interactive shell
    while (1)
    {
        read_command_line(line);
        execute_command_line(line, lwd);
    }

    return 0;
}