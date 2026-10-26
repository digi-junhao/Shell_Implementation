# Task 1 – Basic Commands

## launch_program()

Decides how to handle the command the user typed. It either does nothing, exits the shell, or creates a child process to run the command.

```c
void launch_program(char *args[], int argsc)
{
    ///Empty input: nothing to execute
    if (argsc == 0)
    {
        return;
    }

    ///Built-in command: exit the shell itself
    if (strcmp(args[ARG_PROGNAME], "exit") == 0)
    {
        exit(0);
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
        ///Child process
        child(args, argsc);
    }
    else{
       ///Parent returns to main(), which reaps the child with reap()
    }

    
}
```

There are three cases for the type of arguement passed to the shell:

- If the user just presses Enter (`argsc == 0`), there is nothing to run, so the function returns and the prompt is shown again.
- The `exit` command is handled by the shell itself with `exit(0)`. The child cannot run this command, because it is the shell than needs to close.
- For any other command, the shell calls `fork()` to create a child process.
  - If `fork()` returns a negative value, it means the process creation failed. An error is printed with `perror` and the shell carries on.
  - In the child, 0 is returned and the `child()` function is called to run the command.
  - The parent process (the shell), calls the `wait()` function. This causes the parent process to enter the blocked state, where it waits until the child process has finished and reaps it.



## child()

Turns the child process into the program the user asked for.

```c
void child(char *args[], int argsc)
{
    ///Replace the child process with the requested program
    execvp(args[ARG_PROGNAME], args);

    ///Only reached if execvp fails
    perror(args[ARG_PROGNAME]);
    exit(1);
}
```

- The child calls `execvp(args[ARG_PROGNAME], args)`. This replaces the child's program, which was indentical to the parents, with the requested one (for example `pwd`) and passes it its arguments.

- If `execvp()` succeeds, it never returns, because the processes code will be entirely replaced. The lines after it only run if `execvp()` fails.
- In that case an error is printed and the child exits with `exit(1)`, so it does not carry on running a second copy of the shell.


## Limitations

- Words are split on spaces only. Quotes are not removed, so `echo "hello"` prints the quote marks.


# Task 2 – Commands with Redirection

Redirection is a feature of the shell, not of the command. In `sort txt/phrases.txt > txt/phrases_sorted.txt`, `sort` just writes to standard output; the shell connects standard output to the file before `sort` starts.

## Detecting redirection

- `command_with_redirection(line)` looks through the line for `<` or `>`. If either is found, `main` uses the redirection launcher.
- `find_redirection_operator(args, argsc)` returns the position of `>`, `>>` or `<` in `args`, or `-1` if there is none.

## launch_program_with_redirection()

- There must be a command before the operator and exactly one filename after it. Otherwise `Invalid redirection command` is printed and nothing is run.
- Work out the redirection type and the flags for `open()`:
  - `>` writes output to the file, replacing its contents: `O_WRONLY | O_CREAT | O_TRUNC`
  - `>>` adds output to the end of the file: `O_WRONLY | O_CREAT | O_APPEND`
  - `<` reads input from the file: `O_RDONLY`
- `O_CREAT` means the file is created if it does not exist. New files are created with permissions `0644` (owner can read and write, everyone else can read).
- The operator and filename are removed from `args`: the filename is saved first, then `args[redirection_index]` is set to `NULL`, so the command only sees its own arguments.
- The child sets up the redirection and runs the command; the parent waits for it.

## Redirecting in the child

`child_with_output_redirected()` and `child_with_input_redirected()` work the same way:

- If `open()` fails (for example, the input file does not exist), an error is printed and the child exits.
- `dup2(fd, STDOUT_FILENO)` (or `STDIN_FILENO` for `<`) makes standard output (or input) point to the opened file instead of the terminal.
- `close(fd)` closes the extra descriptor, because the file is now reachable through standard output/input.
- `child()` is called to run it with `execvp`.

This works because the file descriptor table is kept when `execvp` replaces the program (Lecture 3). The new program writes to standard output as usual, without knowing it now goes to a file.

The redirection is done in the child, after `fork()`. The shell's own standard input and output are never changed, so the prompt still appears on the terminal afterwards.



## Limitations

- Only one redirection operator per command is supported, as allowed by the assignment (so `sort < in.txt > out.txt` is not supported).


# Task 3 – Support for cd

## Why cd is a built-in command?

- Each process has its own current working directory.
This means, if a child process called, and we use `execvp()` to replace the child programme with `chdir()` only the child's directory would change. Therefore when the child proccess completes, the shell would still be where it was.
- Therefore `cd` is run inside the shell process itself using `chdir()`.

## Showing the current directory in the prompt

Firstly the shell prompt was updated so that it shows the current working directory, allowing the user to know where they are without using `pwd`.


`[/home/junhao/Documents/softwaresystems/Assignment1 s3]$`

`construct_shell_prompt()` builds the prompt text, including the current directory, in the `shell_prompt` array. Then the `read_command_line()` then prints it to terminal.

```c
void construct_shell_prompt(char shell_prompt[])
{
    char cwd[MAX_PROMPT_LEN - 6];

    if (getcwd(cwd, sizeof(cwd)) == NULL)
    {
        perror("getcwd");
        strcpy(shell_prompt, "[s3]$ ");
        return;
    }

    snprintf(shell_prompt, MAX_PROMPT_LEN, "[%s s3]$ ", cwd);
}
```

- `construct_shell_prompt`creates a new local array `cwd` and does not use `lwd`, as this is used to go into the previous directory for `cd -`. This stores the current working directory, which is 6 less than the maximum prompt length to allow for the characters `[ s3]$` to always be present. 
- It then calls `getcwd()`, and the current directory is copied into the array `cwd`. `snprintf` is then used to build the prompt because it inserts the path into the text and is limited to `MAX_PROMPT_LEN` bytes, so a long path is cut short instead of overflowing the array.
- If `getcwd()` fails, an error is printed and the default prompt `[s3]$ ` is used instead.

## is_cd()

This function is used to check if the command used is a cd command. `is_cd()` returns 1 if the line is a `cd` command and 0 otherwise. 

```c
int is_cd(char line[])
{
    int i = 0;

    ///Skip leading spaces (parse_command also splits on spaces).
    while (line[i] == ' ')
    {
        i++;
    }

    ///"cd" must be followed by a space or the end of the line, so "cdx" is not cd.
    if (line[i] == 'c' && line[i + 1] == 'd' &&
        (line[i + 2] == ' ' || line[i + 2] == '\0'))
    {
        return 1;
    }

    return 0;
}
```

- It checks whether the first word of the line is exactly `cd`.
- Spaces before the first 'real' chracter are skipped, and `cd` must be followed by a space or the end of the line, so a command like `cdx` is not treated as `cd`.
- Note: spaces are treated as separators, the same as in `parse_command`, so the two functions always agree on what the first word is.

## Remembering the previous directory (lwd)

`chdir()` has no memory of the previous directory, so the shell stores it in `lwd` (the last working directory), which `main` passes to `run_cd()`. This allows the command 'cd -' where you go back to the last working directory to exist.

At intialisation of the shell, `init_lwd()` fills `lwd` with the directory the shell starts in.

```c
void init_lwd(char lwd[])
{
    if (getcwd(lwd, MAX_PROMPT_LEN - 6) == NULL)
    {
        perror("getcwd");
        exit(1);
    }
}
```

How `lwd` is kept up to date:

- At start-up, `init_lwd()` fills `lwd` with the starting directory, so `cd -` always has somewhere to go.
- Before changing directory, `run_cd` saves the current directory with `getcwd()`.
- After a successful change, the saved directory is copied into `lwd`. A failed `cd` therefore does not change where `cd -` goes as `lwd` will remain the same.

## run_cd()

This function will implement the change of the shell's current directory, depending on the argument given to `cd`:

- `cd` changes the current working directory to the user's home directory.

- `cd dir` moves the current working directory into the folder dir. Whatever the user types after cd is passed directly to chdir(), so ., .., and full or partial paths all work.

- `cd -` changes to the directory stored in `lwd` and prints it. - At initialisation of the shell, `lwd` is set to the shell's starting/current directory.

- `cd a b` prints `cd: too many arguments`, as the there can only be one arguement passed.

- If the directory does not exist, `chdir()` fails, an error naming the directory is printed (e.g. `cd: nowhere: No such file or directory`), and the shell stays where it is.

```c
void run_cd(char *args[], int argsc, char lwd[])
{
    char current_directory[MAX_PROMPT_LEN - 6];
    char destination[MAX_PROMPT_LEN - 6];
    char *target;
    int saved_current = 1;
    int change_to_previous = 0;

    if (argsc > 2)
    {
        fprintf(stderr, "cd: too many arguments\n");
        return;
    }

    ///Save where we are now; it becomes the previous directory if cd succeeds.
    if (getcwd(current_directory, sizeof(current_directory)) == NULL)
    {
        saved_current = 0;
    }

    if (argsc == 1)
    {
        ///"cd" on its own goes to the home directory.
        target = getenv("HOME");
        if (target == NULL)
        {
            fprintf(stderr, "cd: HOME not set\n");
            return;
        }
    }
    else if (strcmp(args[1], "-") == 0)
    {
        ///Copy first, because lwd is overwritten below.
        strcpy(destination, lwd);
        target = destination;
        change_to_previous = 1;
    }
    else
    {
        target = args[1];
    }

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

    ///Like bash, "cd -" prints the directory it moved to.
    if (change_to_previous)
    {
        printf("%s\n", target);
    }
}
```

- First, the function checks how many arguments were typed. `cd` can only be followed by one arguement, so if `argsc` is more than 2, `cd: too many arguments` is printed and the function returns straight away.

- Next, `getcwd()` saves the folder the shell is currently in to the array `current_directory`. This is done before moving, because if the move works, this folder becomes the previous directory for `cd -`. If `getcwd()` fails (for example, the path is too long for the array), `saved_current` is set to 0. The `cd` still goes ahead, but `cd -` won't be able to return here.

- Then the function decides where to go and stores it in `target`. There are three branches:

  - **`cd` on its own (`argsc == 1`).** There is no folder name, so the shell goes to the user's home folder. `getenv("HOME")` returns the path stored in the `HOME` environment variable. If it returns `NULL`, the variable isn't set, so an error is printed and the function returns.

  - **`cd -` (`args[1]` is `"-"`)** The shell goes back to the previous directory stored in `lwd`. `strcpy()` copies `lwd` into `destination` first, because `lwd` is overwritten later in the function with the folder we are leaving. `change_to_previous` is set to `1` so the function remembers to print the new folder at the end.

  - **Any other argument (`else`)** The target is the folder the user typed, `args[1]`. This can be a folder name, `.`, `..` or a full path, because `chdir()` understands all of these.

- **`chdir(target)`** moves the shell into the new folder. If it returns `-1`, the move failed (for example, the folder doesn't exist), so `perror()` prints the reason, such as `cd: nowhere: No such file or directory`, and the function returns. `lwd` hasn't been changed at this point, so `cd -` still goes to the same place as before.

- **If the move worked and `saved_current` is `1`,** the folder saved at the start in the array `current_directory` is copied into `lwd` with `strcpy()`. The next `cd -` will then return to the folder the user just left.

- **Finally, if `change_to_previous` is `1`,** the new folder is printed with `printf()`, so the user can see where `cd -` took them.

