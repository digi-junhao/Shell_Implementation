
#include "s3.h"

/*
 * The directory displayed in the prompt is kept in lwd by main.
 * The previous directory is separate, because the shell needs both the
 * current path (for the prompt) and the previous path (for "cd -").
 */
static char previous_directory[MAX_PROMPT_LEN - 6];
static int previous_directory_exists = 0;

/*When this function occurs, the path of the current working
directory is copied onto lwd
*/

void init_lwd(char lwd[])
{
    if (getcwd(lwd, MAX_PROMPT_LEN - 6) == NULL)
    {
        perror("failed to retreive working directory");
        exit(1);
    }
}

// Return 1 only when the first token is exactly "cd".
#include <ctype.h>

int is_cd(char line[])
{
    int i = 0;

    // Skip leading whitespace
    while (isspace((unsigned char)line[i]))
    {
        i++;
    }

    // Check first character
    if (line[i] != 'c')
    {
        return 0;
    }
    
    // Check second character
    if (line[i + 1] != 'd')
    {
        return 0;
    }
    // Check that "cd" ends or is followed by whitespace
    if (line[i + 2] == '\0' ||
        isspace((unsigned char)line[i + 2]))
    {
        return 1;
    }

    return 0;
}

/*
 * Execute cd in the shell process. Return to main after handling it.
 * lwd is refreshed to the new current directory so the next prompt is right.
 */
void run_cd(char *args[], int argsc, char lwd[])
{
    char current_directory[MAX_PROMPT_LEN - 6];
    char destination[MAX_PROMPT_LEN - 6];
    const char *target;
    int change_to_previous = 0;

    if (argsc == 0 || args[0] == NULL || strcmp(args[0], "cd") != 0)
    {
        return;
    }

    if (argsc > 2)
    {
        fprintf(stderr, "cd: too many arguments\n");
        return;
    }

    /* Save the current directory before attempting to change it. */
    if (getcwd(current_directory, sizeof(current_directory)) == NULL)
    {
        perror("cd: getcwd");
        return;
    }

    if (argsc == 1)
    {
        /* Bare "cd" means the HOME directory. */
        target = getenv("HOME");
        if (target == NULL || target[0] == '\0')
        {
            fprintf(stderr, "cd: HOME is not set\n");
            return;
        }
    }
    else if (strcmp(args[1], "-") == 0)
    {
        if (!previous_directory_exists)
        {
            fprintf(stderr, "cd: previous directory not set\n");
            return;
        }

        /* Copy the path so the target remains safe while state is updated. */
        snprintf(destination, sizeof(destination), "%s", previous_directory);
        target = destination;
        change_to_previous = 1;
    }
    else
    {
        target = args[1];
    }

    /* chdir must run in this shell process, not in a forked child. */
    if (chdir(target) == -1)
    {
        perror("cd");
        return;
    }

    /* Keep the old current directory for the next "cd -". */
    snprintf(previous_directory, sizeof(previous_directory), "%s",
             current_directory);
    previous_directory_exists = 1;

    /* Refresh the path used by the prompt. */
    if (getcwd(lwd, MAX_PROMPT_LEN - 6) == NULL)
    {
        perror("cd: getcwd");
        return;
    }

    /* Common shell behaviour: "cd -" also prints the destination. */
    if (change_to_previous)
    {
        printf("%s\n", lwd);
    }
}
