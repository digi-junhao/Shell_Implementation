#include "s3.h"

///Initialises lwd (the previous working directory) with the current directory,
///so "cd -" has a valid directory to go to even before the first cd.
void init_lwd(char lwd[])
{
    if (getcwd(lwd, MAX_PROMPT_LEN - 6) == NULL)
    {
        perror("getcwd");
        exit(1);
    }
}

///function returns 1 if the first word is exactly cd and 0 if else
int is_cd(char line[])
{
    int i = 0;

    ///Skip the spaces before an actual character appears
    while (line[i] == ' ')
    {
        i++;
    }

    ///"cd" must be followed by a space or the end of the line.
    if (line[i] == 'c' && line[i + 1] == 'd' &&
        (line[i + 2] == ' ' || line[i + 2] == '\0'))
    {
        return 1;
    }

    return 0;
}

///Runs cd inside the shell process itself:
///lwd holds the previous working directory, used by "cd -".
void run_cd(char *args[], int argsc, char lwd[])
{
    char current_directory[MAX_PROMPT_LEN - 6];
    int saved_current = 1;
    char lwd_destination[MAX_PROMPT_LEN - 6];
    char *target;
    int change_to_previous = 0;

    if (argsc > 2)
    {
        fprintf(stderr, "cd: too many arguments\n");
        return;
    }

    ///Save the current working directory onto a local array
    if (getcwd(current_directory, sizeof(current_directory)) == NULL)
    {
        saved_current = 0;
    }

    ///case if cd is on its own
    if (argsc == 1)
    {
      
        target = getenv("HOME");
        if (target == NULL)
        {
            fprintf(stderr, "cd: HOME not set\n");
            return;
        }
    }

    ///case for cd - , where you want to go back to previous directory
    else if (strcmp(args[1], "-") == 0)
    {
        ///The target directory is the previous directory
        strcpy(lwd_destination, lwd);
        target = lwd_destination;
        change_to_previous = 1;
    }

    else
    {
        target = args[1];
    }


        ///Prints e.g. "cd: nowhere: No such file or directory"
    if (chdir(target) == -1)
    {
        fprintf(stderr, "cd: ");
        perror(target);
        return;
    }

    ///Only update the previous directory once the change has succeeded.
    if (saved_current)
    {
        strcpy(lwd, current_directory);
    }

    ///"cd -" prints the directory it moved to.
    if (change_to_previous)
    {
        printf("%s\n", target);
    }
}