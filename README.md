
# Task 1 – Running Commands

----------

## `launch_program()`

There are three cases that can happen when the user passes a function:

1.  **Nothing typed** - If the user just presses Enter, there's nothing to run, so it returns and the prompt comes back.
2.  **exit** - This command is handled by the shell itself as it is the shell that needs to close not the child process.
4.  **Anything else** - The shell will create a child using `fork()` and the following scenarios could happen:
    -  1)  If `fork()` fails it will return a value less than one,  an error is printed and the shell carries on.
    - 2)   The **child** calls `child()` to run the command.  The **parent** (the shell) uses `wait()` enters a blocked mode and waits for the child to finish executing, then reaps it.

## `child()`


The child uses `execvp()` to run the program entered by the user, passing along any arguments.

If `execvp()` succeeds, it does not return, as the child's program is replaced by the new program. This means the line `perror(args[ARG_PROGNAME])` is only reached if `execvp()` fails, in which case it prints an error message.

----------


//part 2




----------
# Part 3 – Support for cd

Part 3 extends the shell by adding `cd` as a **built-in command**, so the user can change the shell's current working directory.

The approach from Task 1 (forking a child process and running the command with `exec`) doesn't work here. Each process has its own working directory, so if a child process called `chdir()`, only the child's directory would change. As soon as the child terminates, the parent shell would still be in the same place as before. 

---

## Displaying the Current Working Directory

As an extra feature, I changed the prompt so that it shows the current working directory. This makes it much easier for the user to see where they are in the filesystem, especially after using `cd`.

### Storing the directory

First, I added a new array in `s3.main` to hold the current working directory:

```c
char lwd[MAX_PROMPT_LEN - 6];
```

The `- 6` gives room for the extra characters the shell adds around the path (`[`, ` s3]$ `), so that the characters of the directory and the prompt together fit inside `MAX_PROMPT_LEN`.

### Updating the prompt functions

This change meant that the provided `read_command_line` and `construct_shell_prompt` functions also had to be modified so that `lwd` could be passed into them.

Inside `construct_shell_prompt`, `getcwd()` is called to get the current working directory and copy it into `lwd`:

- **If `getcwd()` fails**, an error is printed with `perror()` and the shell will print the original prompt, `[s3]$`.
- **If it succeeds**, the directory is included in the prompt, for example:

```
[/home/junhao/Documents/softwaresystems/Assignment1 s3]$
```
### code 

```c
void construct_shell_prompt(char shell_prompt[], char lwd[])
{
    // Get the current working directory.
    if (getcwd(lwd, MAX_PROMPT_LEN - 6) == NULL)
    {
        perror("getcwd");
        snprintf(shell_prompt, MAX_PROMPT_LEN, "[s3]$ ");
        return;
    }

    // Construct the prompt using the current directory.
    snprintf(shell_prompt, MAX_PROMPT_LEN, "[%s s3]$ ", lwd);
}
```

----------

## Actual Implementation