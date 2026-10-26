#include "s3.h"

int main(int argc, char *argv[])
{

    /// Stores the command line input
    char line[MAX_LINE];

    /// Stores the last working directory
    ///-6 is needed to keep account of the charcters [ s3]$ which totals to 6 characters
    char lwd[MAX_PROMPT_LEN - 6];

    /// Implement this function: initializes lwd with the cwd (using getcwd)
    init_lwd(lwd);

    // Stores pointers to command arguments.
    /// The first element of the array is the command name.
    char *args[MAX_ARGS];

    /// Stores the number of arguments
    int argsc;

    /// Stores pointers to each command of a pipeline
    char *commands[MAX_COMMANDS];

    while (1)
    {

        // After constructomg this command the arguement of lwd is not needed like before
        read_command_line(line);

        if (is_cd(line))
        {
            /// cd command
            parse_command(line, args, &argsc);
            run_cd(args, argsc, lwd);
        }

         else if (command_with_pipes(line))
        {
            /// Command with pipes
            int command_count = split_pipe_commands(line, commands);
            int children_started = launch_program_with_pipes(commands, command_count);
            for (int i = 0; i < children_started; i++)
            {
                reap();
            }
        }

        else if (command_with_redirection(line))
        {
            /// Command with redirection
            parse_command(line, args, &argsc);
            launch_program_with_redirection(args, argsc);
            reap();
        }


        else
        {
            /// Basic command
            parse_command(line, args, &argsc);
            launch_program(args, argsc);
            reap();
        }
    }

    return 0;
}
