#include "s3.h"

int main(int argc, char *argv[])
{
    ///Stores the command line input
    char line[MAX_LINE];

    ///Stores the previous working directory
    char lwd[MAX_PROMPT_LEN - 6];

    ///Initialise the previous working directory
    init_lwd(lwd);

    while (1)
    {
        read_command_line(line);

        ///Part 5: Batched commands
        if (command_with_batches(line))
        {
            run_batch_commands(line, lwd);
        }

        ///Parts 1-4: Single commands
        else
        {
            execute_single_command(line, lwd);
        }
    }

    return 0;
}