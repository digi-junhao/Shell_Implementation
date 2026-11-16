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




# Task 4 – Commands with Pipes

As learnt in lectures, a pipe allows for inter process communication (IPC). This lets the output of one process/command become the input of the another process/command. In `cat txt/phrases.txt | sort`, `cat` writes to its standard output and `sort` reads from its standard input as normal. However the pointers within the file directory table for standard input and output have been changed to write and read to a pipe instead, so neither program knows a pipe is being used.

Note: As an extention pipes with redirections was also implemented


## Detecting pipes in main

A new branch was added within `main` for commands that contain a pipe.

```c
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
```

- Important - The pipe branch has to come before the redirection branch. Otherwise a line like `sort < txt/phrases.txt | wc -l` goes to the redirection branch because it contains a `<`, and the pipes are never handled.

- `main` calls `reap()` once for every child that was crated, so no zombie processes are left behind.

- All the children are started before any are reaped. This is because if the programme waited for child process A to finish and then created child process B to read it, processes A could fill the pipe (64Kb) and get stuck, because nothing would be reading from it.

## command_with_pipes()

This function will check if the line contains a pipe. It returns 1 if a `|` is found and 0 otherwise, similar to checking for cd or a redirection.

```c
int command_with_pipes(char line[])
{
    for (int i = 0; line[i] != '\0'; i++)
    {
        if (line[i] == '|')
        {
            return 1;
        }
    }

    return 0;
}
```

- The function goes through the line one character at a time until it reaches the end.
- It returns 1 as soon as a `|` is found, otherwise it returns 0.

## split_pipe_commands()

This function splits the line containing many commands into separate commands. It returns the number of commands, or 0 if the pipeline is not valid.

```c
int split_pipe_commands(char line[], char *commands[])
{
    ///There should be one more command than pipes
    int pipe_count = 0;
    for (int i = 0; line[i] != '\0'; i++)
    {
        if (line[i] == '|')
        {
            pipe_count++;
        }
    }

    int command_count = 0;
    char *command = strtok(line, "|");
    while (command != NULL && command_count < MAX_COMMANDS)
    {
        commands[command_count] = command;
        command_count++;
        command = strtok(NULL, "|");
    }

    if (command_count != pipe_count + 1)
    {
        fprintf(stderr, "Invalid pipeline\n");
        return 0;
    }

    ///A command made only of spaces is also missing
    for (int i = 0; i < command_count; i++)
    {
        int j = 0;
        while (commands[i][j] == ' ')
        {
            j++;
        }

        if (commands[i][j] == '\0')
        {
            fprintf(stderr, "Invalid pipeline\n");
            return 0;
        }
    }

    return command_count;
}
```

- First the number of `|` symbols is counted.

- The line is then split at each `|` using `strtok`, the same way `parse_command` splits words at each space. Each command is stored in the `commands` array. The number of commands is also calculated.

- For a valid pipe command, the number of commands must be one more than the number of pipes. If this rule is not followed, for example `ls | `, `Invalid pipeline` is printed and `0` is returned. This happens because `strtok()` skips the trailing pipe and does not return an extra command for it.

- To extend the feature of detecting incorrect pipes an additonal part was created to detect empty space between two real commands such as  `ls|   | wd`. It works by counting if every character in that particular command is a space (" ") character.

## launch_program_with_pipes()

This function will start every command in the pipeline and connects them with pipes. It returns the number of children it started, so `main` knows how many child processes require reaping.

```c
int launch_program_with_pipes(char *commands[], int command_count)
{
    char *args[MAX_ARGS];
    int argsc;

    ///One pipe between each pair of neighbouring commands
    int pipes[MAX_COMMANDS][2];
    int pipe_count = command_count - 1;

    ///The shell creates all the pipes before forking, so every child inherits them
    for (int i = 0; i < pipe_count; i++)
    {
        if (pipe(pipes[i]) < 0)
        {
            perror("pipe");
            close_pipes(pipes, i);
            return 0;
        }
    }

    int children_started = 0;

    for (int i = 0; i < command_count; i++)
    {
        int return_val = fork();

        if (return_val < 0)
        {
            perror("fork");
            break;
        }
        else if (return_val == 0)
        {
            ///Every command except the first reads from the pipe before it
            if (i > 0)
            {
                dup2(pipes[i - 1][0], STDIN_FILENO);
            }

            ///Every command except the last writes into the pipe after it
            if (i < command_count - 1)
            {
                dup2(pipes[i][1], STDOUT_FILENO);
            }

            ///The pipes are now reached through stdin and stdout, so close the originals
            close_pipes(pipes, pipe_count);

            parse_command(commands[i], args, &argsc);
            child_with_redirection(args, argsc);
        }

        children_started++;
    }

    ///The shell does not use the pipes itself, so it closes all of them
    close_pipes(pipes, pipe_count);

    return children_started;
}
```

- The pipes are created in the parent before any children are forked. An array of the size MAX_COMMANDS is created with each index having the ability to store a pipe containing the read end, and write. `pipes[i][0]` representing the read end of pipe i.

- Pipes are created before forking because the file descriptor table is inherited from the parent that called it for all child processes at `fork()`. 

- When a child is created it enters the `else if(){}` section of the code. This is because `return_val` is 0. For every child process, the function `dup2()` redirects the `standard input` pointer in the FDT to the read end of the pipe, and the `standard output` pointer to the write end of the **next** pipe. 

- The child can now use standard input and output to communicate through the pipes, without the command needing to know they have been redirected. This means the  original pipe descriptors can be closed. The command is split into words using `parse_command()` and executed with `child_with_redirection()`.


- The parent process does not enter the `else if (return_val == 0)` section because its `return_val` is greater than 0. Instead, it increments `children_started` for each child successfully created.

- Once all children have been forked, the shell closes all its copies of the pipes. This is important because a command like `wc` only finishes when it reaches the end of its input, which happens when all copies of the pipe's write end are closed. If the shell kept its copy open, `wc` could wait indefinitely.

- If `pipe()` fails, any pipes already created are closed and the function returns `0`. If `fork()` fails, the loop stops and the function returns the number of children already started, which `main` can use to reap them. The loop uses `i` to determine which pipes each child needs, allowing the same code to handle pipelines of different lengths.

## close_pipes()

This function will close both the write and read ends for every pipe in the child. This will not effect the pipes on other process as each process has its own seperate file directory table

Both the child processes that handle the commands and the parent process that created them requires this function.

```c
void close_pipes(int pipes[][2], int pipe_count)
{
    for (int i = 0; i < pipe_count; i++)
    {
        close(pipes[i][0]);
        close(pipes[i][1]);
    }
}
```

- The loop goes through each pipe within the array and closes its read end and its write end.

## child_with_redirection()

Runs one command of the pipeline inside the child. If the command also has a redirection operator, the file redirection is done on top of the pipe.

```c
void child_with_redirection(char *args[], int argsc)
{
    int redirection_index = find_redirection_operator(args, argsc);

    ///If there is no redirection, run the command as normal
    if (redirection_index == -1)
    {
        child(args, argsc);
    }

    if (redirection_index == 0 || redirection_index + 2 != argsc)
    {
        fprintf(stderr, "Invalid redirection command\n");
        exit(1);
    }

    char *symbol = args[redirection_index];
    char *filename = args[redirection_index + 1];

    ///Remove the operator and filename from the arguments
    args[redirection_index] = NULL;

    if (strcmp(symbol, "<") == 0)
    {
        child_with_input_redirected(args, redirection_index, filename);
    }
    else if (strcmp(symbol, ">>") == 0)
    {
        child_with_output_redirected(args, redirection_index, filename, O_WRONLY | O_CREAT | O_APPEND);
    }
    else
    {
        child_with_output_redirected(args, redirection_index, filename, O_WRONLY | O_CREAT | O_TRUNC);
    }
}
```

- `find_redirection_operator()` from Task 2 looks for `<`, `>` or `>>`. If there is none, `child()` is called and the command runs as normal.
- If there is one, the same check as Task 2 is done. There must be a command before the operator and exactly one filename after it, otherwise an error is printed and the child exits.
- The operator and filename are saved, and `args[redirection_index]` is set to `NULL` so the command only sees its own arguments.
- The Task 2 functions `child_with_input_redirected()` and `child_with_output_redirected()` are then called with the right flags, so they are reused without any changes.
- The file redirection happens after the pipe redirection, so the file replaces the pipe. In `cat txt/phrases.txt | sort > txt/sorted.txt | wc -l`, the sorted text goes into the file and the stream is broken at that point, so `wc` receives nothing and prints 0.


# Task 5 – Batched Commands

Batched commands allow the shell to execute multiple independent commands sequentially, separated by semicolons (`;`).

For example:

```bash
echo hello ; pwd ; ls
```

The shell first executes `echo hello`, waits for it to finish, then executes `pwd`, followed by `ls`.

Unlike pipes, batched commands do not pass their output to the next command. Each command is executed independently, regardless of whether the previous command succeeded or failed.

The implementation reuses the functions from Tasks 1–4 rather than creating separate execution logic for batched commands.

## command_with_batches()

This function checks whether the input line contains a semicolon (`;`). It returns `1` if a semicolon is found and `0` otherwise.

```c
int command_with_batches(char line[])
{
    for (int i = 0; line[i] != '\0'; i++)
    {
        if (line[i] == ';')
        {
            return 1;
        }
    }

    return 0;
}
```

- The function goes through the input line one character at a time.
- If a semicolon is found, it returns `1`, indicating that the input contains batched commands.
- If the end of the string is reached without finding a semicolon, it returns `0`.
- This uses the same approach as `command_with_pipes()` from Task 4.

## split_batch_commands()

This function separates a line containing multiple commands into individual commands. It returns the number of commands, or `0` if the batch is invalid.

```c
int split_batch_commands(char line[], char *commands[])
{
    int command_count = 1;
    commands[0] = line;

    for (int i = 0; line[i] != '\0'; i++)
    {
        if (line[i] == ';')
        {
            if (command_count >= MAX_COMMANDS)
            {
                fprintf(stderr, "Too many batched commands\n");
                return 0;
            }

            ///Replace the semicolon with the end of a string
            line[i] = '\0';

            ///The next command begins after the semicolon
            commands[command_count] = &line[i + 1];
            command_count++;
        }
    }

    ///Check that none of the commands are empty
    for (int i = 0; i < command_count; i++)
    {
        int j = 0;

        while (commands[i][j] == ' ' || commands[i][j] == '\t')
        {
            j++;
        }

        if (commands[i][j] == '\0')
        {
            fprintf(stderr, "Invalid batch\n");
            return 0;
        }
    }

    return command_count;
}
```

- Initially, `command_count` is set to `1`, because the input represents at least one command before it is split.
- The function searches the input line for semicolons.
- When a semicolon is found, it is replaced with `'\0'`, which marks the end of a C string.
- `commands[command_count] = &line[i + 1]` stores a pointer to the beginning of the next command.
- The number of commands is increased each time a semicolon is encountered.
- The function checks that the number of commands does not exceed `MAX_COMMANDS`.
- Finally, each command is checked to ensure it is not empty or made entirely of spaces and tabs.

For example:

```bash
echo hello ; pwd ; echo goodbye
```

The function separates this into:

```text
commands[0] = "echo hello "
commands[1] = " pwd "
commands[2] = " echo goodbye"
```

The returned `command_count` is `3`.

An important detail is that the function does not use `strtok()`. This is because `parse_command()` and `split_pipe_commands()` already use `strtok()`, which maintains internal parsing state.

By manually replacing semicolons with `'\0'`, the individual commands remain available for subsequent parsing without interfering with this state.

## execute_single_command()

This function executes one command using the existing implementations from Tasks 1–4.

Previously, the logic for identifying different command types was contained directly inside the main loop in `s3main.c`.

This logic has now been moved into a separate function so that it can be reused when processing each command in a batch.

```c
void execute_single_command(char line[], char lwd[])
{
    char *args[MAX_ARGS];
    int argsc;
    char *commands[MAX_COMMANDS];

    ///Part 3: Change directory
    if (is_cd(line))
    {
        parse_command(line, args, &argsc);
        run_cd(args, argsc, lwd);
    }

    ///Part 4: Pipes
    else if (command_with_pipes(line))
    {
        int command_count = split_pipe_commands(line, commands);

        if (command_count == 0)
        {
            return;
        }

        int children_started = launch_program_with_pipes(commands, command_count);

        for (int i = 0; i < children_started; i++)
        {
            reap();
        }
    }

    ///Part 2: Redirection
    else if (command_with_redirection(line))
    {
        parse_command(line, args, &argsc);
        launch_program_with_redirection(args, argsc);
        reap();
    }

    ///Part 1: Basic command
    else
    {
        parse_command(line, args, &argsc);
        launch_program(args, argsc);
        reap();
    }
}
```

- First, the function checks whether the command is `cd`. If it is, `run_cd()` is called directly in the shell process so the directory change persists.
- Next, it checks whether the command contains pipes. If pipes are found, the existing Task 4 functions are used to split and execute the pipeline.
- The shell calls `reap()` once for each child process created by the pipeline.
- If the command contains redirection but no pipes, the existing Task 2 functions handle it.
- Otherwise, the command is executed using `launch_program()` from Task 1.

The order of these checks is important. Pipes must be checked before redirection so that commands containing both features are handled correctly.

The `lwd` array is also passed into the function so that batched `cd` commands can update the shell's previous working directory.

## run_batch_commands()

This function executes all commands within a batch sequentially.

```c
void run_batch_commands(char line[], char lwd[])
{
    char *commands[MAX_COMMANDS];

    ///Split the input into separate commands
    int command_count = split_batch_commands(line, commands);

    ///Stop if the batch is invalid
    if (command_count == 0)
    {
        return;
    }

    ///Execute each command in order
    for (int i = 0; i < command_count; i++)
    {
        execute_single_command(commands[i], lwd);
    }
}
```

- `split_batch_commands()` first separates the input line into individual commands.
- If the batch is invalid, the function returns without executing any commands.
- Otherwise, a `for` loop goes through each command in order.
- Each command is passed to `execute_single_command()`, which determines how it should be executed.
- The existing execution functions wait for their child processes to finish before returning, so commands within the batch execute sequentially.
- If an individual command fails, the loop still continues to the next command.

For example:

```bash
echo first ; cat nonexistent.txt ; echo third
```

Even though `cat` fails because the file does not exist, `echo third` still executes.

This satisfies the assignment requirement that commands in a batch execute independently of the success or failure of previous commands.

## Changes to s3main.c

The main function has been simplified to distinguish between batched commands and individual commands.

```c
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
```

- `read_command_line()` reads the command entered by the user.
- `command_with_batches()` checks whether the input contains any semicolons.
- If semicolons are found, `run_batch_commands()` splits and executes the individual commands.
- Otherwise, `execute_single_command()` processes the input normally using the existing functionality.
- The main loop continues running until the shell is exited.

The batch check must occur before checking for `cd`, pipes or redirection.

For example:

```bash
cd txt ; pwd
```

If `is_cd()` were checked first, the entire input would incorrectly be treated as a single `cd` command.

By splitting the batch first, the shell executes `cd txt` and then `pwd`, correctly displaying the new working directory.

## Testing

The following tests were completed successfully.

**1. Multiple basic commands**

```bash
echo first ; echo second ; echo third
```

Expected output:

```text
first
second
third
```

This confirmed that multiple commands execute sequentially in the correct order.

**2. Continuing after a failed command**

```bash
echo first ; cat nonexistent.txt ; echo third
```

The shell displayed an error for the missing file but still executed `echo third`.

This confirmed that an unsuccessful command does not prevent subsequent commands from executing.

**3. Combining batched commands with cd**

```bash
cd txt ; pwd ; cd - ; pwd
```

The first `pwd` displayed the `txt` directory. After `cd -`, the second `pwd` displayed the original project directory.

This confirmed that directory changes persist between commands in the same batch.

**4. Combining pipes, redirection and batched commands**

```bash
echo hello | wc -c > /tmp/s3_batch_test.txt ; cat /tmp/s3_batch_test.txt ; echo finished
```

Expected output:

```text
6
finished
```

This confirmed that batched commands work alongside the piping and redirection functionality implemented in Tasks 2 and 4.

## Limitations

- Commands are separated at every semicolon, including semicolons inside quotation marks. Full quotation handling is not implemented.
- Empty commands, such as those in `echo hello ;; pwd`, cause the entire batch to be rejected.
- The number of commands in a batch is limited by `MAX_COMMANDS`.
- The implementation uses the existing command parser, so its limitations regarding spaces, quotation marks and arguments still apply.

Overall, Task 5 extends the shell by supporting sequential execution of independent commands while reusing the functionality implemented in Tasks 1–4.


# Task 6 – Subshells

Subshells allow a group of commands to execute inside a separate shell process. Commands inside parentheses `()` run independently of the parent shell, meaning changes such as changing the working directory do not affect the parent.

For example:

```bash
pwd ; (cd txt ; pwd) ; pwd
```

The first and last `pwd` commands display the original directory, while the command inside the subshell displays the `txt` directory.

The implementation uses `fork()` and `execvp()` to start a new instance of our shell and reuses the existing command execution functions from Tasks 1–5.

## Supporting argc and argv in s3main.c

The `main()` function was updated so that the shell can execute a command supplied through its command-line arguments.

For example:

```bash
./s3 -c "echo hello ; pwd"
```

- `argc` stores the number of arguments.
- `argv[1]` contains `-c`, which indicates that a command has been supplied.
- `argv[2]` contains the command to execute.
- The command is copied into `line` because our parsing functions modify the input string.
- `execute_command_line()` executes the supplied command.
- The shell then exits instead of entering its interactive loop.

If no arguments are provided, the shell continues running interactively as before.

## execute_command_line()

This function provides a shared entry point for executing commands.

- If the line contains batched commands, `run_batch_commands()` is called.
- Otherwise, `execute_single_command()` is called.
- Both interactive shells and subshells use this function, avoiding duplicated execution logic.

## is_subshell()

This function checks whether a command is enclosed in parentheses.

For example:

```bash
(cd txt ; pwd)
```

- Leading spaces and tabs are skipped.
- The first non-space character must be `(`.
- The last non-space character must be `)`.
- Additional parentheses inside the command are rejected because nested subshells are not supported.

The function returns `1` if the command is recognised as a subshell and `0` otherwise.

## run_subshell()

This function creates and executes a subshell.

The function first removes the surrounding parentheses to obtain the command that must be executed.

It then calls:

```c
int return_val = fork();
```

This creates a child process.

In the child process:

```c
char *args[] = {"s3", "-c", command, NULL};

execvp("/proc/self/exe", args);
```

- The new process executes another instance of our `s3` shell.
- The `-c` argument tells the new shell to execute the supplied command.
- `/proc/self/exe` refers to the currently running executable on Linux.
- If `execvp()` succeeds, the child process is replaced by the new shell program.
- If `execvp()` fails, an error is printed and the child exits.

Meanwhile, the parent calls `wait(NULL)` to wait for the subshell to finish.

Because the subshell is a separate process, changes to its working directory do not affect the parent shell.

## Updating batched command handling

The functions `command_with_batches()` and `split_batch_commands()` were updated to recognise semicolons only when they appear outside parentheses.

An integer variable called `depth` tracks whether the parser is inside a subshell.

- When `(` is encountered, `depth` increases.
- When `)` is encountered, `depth` decreases.
- A semicolon is treated as a batch separator only when `depth == 0`.

For example:

```bash
echo start ; (cd txt ; pwd) ; echo finished
```

This is separated into three commands, keeping the two commands inside the subshell together.

## Updating pipeline handling

The functions `command_with_pipes()` and `split_pipe_commands()` were similarly updated to distinguish between pipes inside and outside parentheses.

For example:

```bash
(echo hello | wc -c) | cat
```

The pipe inside the parentheses belongs to the subshell, while the pipe outside the parentheses connects the subshell to `cat`.

The pipeline execution function was also updated to check whether an individual pipeline command is a subshell.

If it is, the pipeline child calls `run_subshell()` and then exits.

Because the new subshell inherits its standard input and output connections, it can communicate through pipes like an ordinary command.

## Testing

The following tests were completed successfully.

**1. Directory isolation**

```bash
pwd ; (cd txt ; pwd) ; pwd
```

The shell displayed the original directory, then the `txt` directory, and finally the original directory again.

**2. Subshell inside a pipeline**

```bash
(cd txt ; pwd) | cat
```

The command correctly displayed the path to the `txt` directory, without changing the parent's directory.

**3. Pipeline inside a subshell**

```bash
(echo hello | wc -c) | cat
```

Expected output:

```text
6
```

The output confirmed that pipes inside and outside the subshell were handled correctly.

**4. Subshell receiving piped input**

```bash
echo hello | (cat ; echo finished)
```

Expected output:

```text
hello
finished
```

This confirmed that a subshell can receive input through a pipe and execute multiple batched commands.

## Limitations

- Nested subshells are not supported, as allowed by the assignment.
- Parentheses inside quoted strings are not handled specially.
- The implementation relies on `/proc/self/exe`, which is Linux-specific.
- The existing argument parsing and quotation-handling limitations from previous tasks still apply.

Overall, Task 6 extends the shell by allowing groups of commands to run in separate processes while supporting integration with batched commands and pipelines.


# Task 7 – Nested Subshells

Task 7 extends the subshell functionality implemented in Task 6 by allowing subshells to be nested to multiple levels.

For example:

```bash
pwd ; (cd txt ; (cd .. ; pwd) ; pwd) ; pwd
```

The outer subshell changes into the `txt` directory, while the inner subshell changes back to the parent directory. When the inner subshell finishes, the outer subshell remains in `txt`.

This works because every subshell runs in a separate process, so changes to its working directory do not affect the parent process.

To support nested subshells, the command parsing functions were updated to use a stack to track matching parentheses.

## Using a stack to match parentheses

A stack is a Last In, First Out (LIFO) data structure.

- When an opening parenthesis `(` is encountered, it is pushed onto the stack.
- When a closing parenthesis `)` is encountered, the most recent unmatched opening parenthesis is popped.
- If a closing parenthesis is encountered while the stack is empty, the parentheses are invalid.
- At the end of the command, the stack must be empty for the parentheses to be correctly matched.

The implementation uses a C array to represent the stack and an integer called `top` to track its most recent element.

```c
char stack[MAX_LINE];
int top = -1;
```

Initially, `top` is `-1`, indicating that the stack is empty.

To push an opening parenthesis:

```c
top++;
stack[top] = '(';
```

To pop a matching opening parenthesis:

```c
top--;
```

This allows the parser to recognise multiple levels of nested subshells.

## valid_parentheses()

This function was added in `part7.c` to check that every opening parenthesis has a matching closing parenthesis.

```c
int valid_parentheses(char line[])
{
    char stack[MAX_LINE];
    int top = -1;

    for (int i = 0; line[i] != '\0'; i++)
    {
        if (line[i] == '(')
        {
            ///Check that the stack is not full
            if (top + 1 >= MAX_LINE)
            {
                return 0;
            }

            ///Push the opening parenthesis onto the stack
            top++;
            stack[top] = '(';
        }
        else if (line[i] == ')')
        {
            ///Check that there is a matching opening parenthesis
            if (top == -1 || stack[top] != '(')
            {
                return 0;
            }

            ///Pop the matching opening parenthesis
            top--;
        }
    }

    ///The stack must be empty when all parentheses are matched
    return top == -1;
}
```

- The function examines each character of the command.
- Opening parentheses are pushed onto the stack.
- Closing parentheses are matched against the top of the stack.
- The function returns `0` if a closing parenthesis has no matching opening parenthesis or if opening parentheses remain unmatched.
- Otherwise, it returns `1`.

The function is called at the beginning of `execute_command_line()`.

```c
if (!valid_parentheses(line))
{
    fprintf(stderr, "Invalid parentheses\n");
    return;
}
```

This prevents commands with unmatched parentheses from being executed.

## Updating is_subshell()

The `is_subshell()` function in `part6.c` was updated to support nested parentheses.

Previously, the function rejected any additional parentheses inside a subshell.

Now, it uses a stack to store the positions of opening parentheses and match them with closing parentheses.

The function also checks that the outermost parentheses enclose the entire command.

For example:

```bash
((pwd))
```

This is recognised as a valid nested subshell.

However:

```bash
(pwd) echo hello
```

is not recognised as one complete subshell because the outer parentheses do not enclose the entire command.

## Updating split_batch_commands()

The `split_batch_commands()` function in `part5.c` was updated to use a stack when separating batched commands.

A semicolon is treated as a batch separator only when the stack is empty:

```c
else if (line[i] == ';' && top == -1)
```

This ensures that semicolons inside nested subshells are preserved.

For example:

```bash
echo start ; (cd txt ; (cd .. ; pwd) ; pwd) ; echo finished
```

The parent shell separates this into three commands:

1. `echo start`
2. `(cd txt ; (cd .. ; pwd) ; pwd)`
3. `echo finished`

The commands inside the parentheses are handled by their respective subshells.

## Updating split_pipe_commands()

The `split_pipe_commands()` function in `part4.c` was also updated to use a stack.

A pipe is treated as a separator only when the stack is empty:

```c
else if (line[i] == '|' && top == -1)
```

This allows nested subshells to contain their own pipelines without interfering with pipelines in the parent shell.

For example:

```bash
((echo hello | wc -c) | cat) | cat
```

The outermost pipe connects the entire subshell to `cat`, while the pipes inside the parentheses are handled by the nested shell processes.

## Reusing run_subshell()

No major changes were needed to `run_subshell()` from Task 6.

The function already uses `fork()` and `execvp()` to create another instance of our shell.

Each new shell can recognise and execute further subshell commands using the same functions.

Therefore, once the restriction on nested parentheses was removed and the parsing functions were updated, multiple levels of subshell nesting became possible.

## Testing

The following tests were completed successfully.

**1. Nested subshells with directory changes**

```bash
pwd ; (cd txt ; (cd .. ; pwd) ; pwd) ; pwd
```

The shell printed the original project directory, the project directory from the inner subshell, the `txt` directory from the outer subshell, and finally the original directory again.

This confirmed that directory changes inside nested subshells do not affect their parent processes.

**2. Nested subshells with pipelines**

```bash
((echo hello | wc -c) | cat) | cat
```

Expected output:

```text
6
```

This confirmed that pipes at different levels of subshell nesting were correctly separated and executed.

**3. Unmatched opening parenthesis**

```bash
((pwd)
```

Expected output:

```text
Invalid parentheses
```

**4. Unmatched closing parenthesis**

```bash
(pwd))
```

Expected output:

```text
Invalid parentheses
```

Both invalid commands produced the expected error messages.

**5. Shell continues after invalid input**

```bash
echo working
```

Expected output:

```text
working
```

This confirmed that invalid parentheses do not terminate the shell.

## Limitations

- Parentheses inside quoted strings are still treated as subshell syntax.
- The parser does not support the full grammar of Bash.
- Stack capacity is limited by `MAX_LINE`.
- The implementation relies on the existing Linux-specific subshell execution method using `/proc/self/exe`.

Overall, Task 7 extends the shell to support multiple levels of nested subshells using stack-based parentheses matching, while reusing the existing command execution and process management functionality.


# Task 8 – Stretch Goals

Two additional features were implemented to extend the functionality of the shell:

1. Combined input and output redirection.
2. Globbing using the `*` and `?` wildcard characters.

These features build on the existing implementations from Tasks 1–7.

## Extension 1 – Combined Input and Output Redirection

Previously, the shell supported either input redirection (`<`) or output redirection (`>` and `>>`) within a single command.

The implementation has now been extended to support multiple redirection operators in the same command.

For example:

```bash
sort < input.txt > output.txt
```

In this example, `sort` reads from `input.txt` and writes the sorted output into `output.txt`.

### child_with_multiple_redirections()

A new function called `child_with_multiple_redirections()` was added in `part8.c`.

This function loops through the arguments and checks for redirection operators.

- `<` opens a file using `O_RDONLY` and redirects standard input using `dup2()`.
- `>` opens a file using `O_WRONLY | O_CREAT | O_TRUNC` and redirects standard output.
- `>>` opens a file using `O_WRONLY | O_CREAT | O_APPEND` and redirects standard output.

Each operator must be followed by a filename.

Ordinary command arguments are stored in a separate array called `command_args`, while redirection operators and filenames are removed.

After all redirections have been applied, the function calls:

```c
child(command_args, command_argsc);
```

This executes the requested program after its standard input and output have been configured.

The key difference from the original Task 2 implementation is that multiple redirections can be applied before the program is executed.

### Updating launch_program_with_redirection()

The existing `launch_program_with_redirection()` function in `part2.c` was simplified.

The parent process still uses `fork()` to create a child and waits for it to finish.

However, the child now calls:

```c
child_with_multiple_redirections(args, argsc);
```

This replaces the previous approach of choosing between input and output redirection.

The original helper functions remain available in `part2.c`.

### Integration with pipelines

The `child_with_redirection()` function in `part4.c` was updated to call:

```c
child_with_multiple_redirections(args, argsc);
```

This allows pipeline commands to use multiple file redirections.

For example:

```bash
cat < input.txt | sort > output.txt
```

Redirection can also override a pipe connection.

For example:

```bash
sort < input.txt > output.txt | wc -c
```

Here, `sort` writes to `output.txt` instead of the pipe, so `wc -c` receives no data and prints `0`.

### Testing combined redirection

The following commands were tested successfully:

```bash
sort < /tmp/s3_unsorted.txt > /tmp/s3_sorted.txt
```

```bash
cat < /tmp/s3_unsorted.txt | sort > /tmp/s3_pipeline_sorted.txt
```

```bash
sort < /tmp/s3_unsorted.txt > /tmp/s3_both_pipeline.txt | wc -c
```

These tests confirmed that input and output redirection can be combined, including within pipelines.

## Extension 2 – Globbing

Globbing allows the shell to expand wildcard patterns into matching filenames before executing a command.

Two wildcard characters are supported:

- `*` matches zero or more characters.
- `?` matches exactly one character.

For example:

```bash
echo *.c
```

Expands the pattern into the C source files in the current directory.

Similarly:

```bash
echo part?.c
```

Matches filenames such as `part0.c`, `part1.c`, and `part8.c`.

### contains_wildcard()

The `contains_wildcard()` function was added to `part8.c`.

It checks each character in an argument to determine whether it contains `*` or `?`.

The function returns `1` if a wildcard is found and `0` otherwise.

This follows the same approach as the existing functions for detecting redirection and pipes.

### child_with_globbing()

The `child_with_globbing()` function expands wildcard arguments before executing the requested command.

The implementation uses the POSIX `glob()` library function, included through:

```c
#include <glob.h>
```

The function loops through the command arguments.

- Arguments without wildcards are copied directly into `expanded_args`.
- Arguments containing wildcards are passed to `glob()`.
- Matching filenames are added to `expanded_args`.
- The expanded argument array is passed to `execvp()`.

The `glob_t` structure stores the matching filenames.

The following flags are used:

- `GLOB_NOCHECK` preserves the original pattern when no filenames match.
- `GLOB_APPEND` allows results from multiple wildcard arguments to be combined.

The function also checks that the expanded arguments do not exceed `MAX_ARGS`.

The memory allocated by `glob()` is released using `globfree()` if execution fails.

### Updating child()

The `child()` function in `part1.c` was updated to call:

```c
child_with_globbing(args, argsc);
```

Previously, `child()` called `execvp()` directly.

Now wildcard expansion happens before `execvp()` executes the program.

Because the existing command execution functions all use `child()`, globbing is available to basic commands, pipelines and commands with file redirection.

### Testing globbing

The following tests were completed successfully.

**1. Expanding all C source files**

```bash
echo *.c
```

The shell printed the matching C source filenames.

**2. Expanding filenames with one variable character**

```bash
echo part?.c
```

The shell printed `part0.c` through `part8.c`.

**3. Globbing with pipes**

```bash
echo part?.c | wc -w
```

Expected output:

```text
9
```

This confirmed that the expanded filenames were correctly passed through the pipeline.

**4. Globbing with output redirection**

```bash
echo part?.c > /tmp/s3_globbing_test.txt
```

The output file contained all nine matching filenames.

This confirmed that globbing works alongside file redirection.

## Limitations

- The shell does not fully support quotation marks or escaping, so wildcard characters inside quotes may still be expanded.
- Redirection filenames are handled separately and are not expanded using globbing.
- The number of expanded arguments is limited by `MAX_ARGS`.
- The globbing implementation uses the POSIX `glob()` library, rather than implementing its own filename-matching algorithm.
- More advanced shell features such as background job control, command history and tab completion have not been implemented.

Overall, these extensions improve the shell's flexibility by supporting multiple file redirections in one command and automatically expanding wildcard filename patterns.


## Final Audit Improvements

Following integration testing, several improvements were made to the shell.

### Process management

Removed a redundant `reap()` call after `launch_program_with_redirection()`, as the function already waits for its child process.

### Redirection validation

Added checks to `child_with_multiple_redirections()` to reject malformed redirection syntax before opening any files.

For example:

```bash
echo hello > < output.txt
```

Now produces an error instead of attempting to create an incorrectly named file.

### Subshell redirection

Extended the shell to support input and output redirection around subshells, including nested subshells.

Examples:

```bash
(echo hello) > output.txt
(cat) < input.txt > output.txt
((echo nested) | cat) > output.txt
```

The implementation uses `find_subshell_end()` to identify the outer subshell and `run_subshell_with_redirection()` to apply redirection using the existing shell execution functions.

Subshell redirection was also integrated into pipelines.

### Compilation

Compile the shell on Linux using:

```bash
gcc -Wall -Wextra *.c -o s3
```

Run the shell using:

```bash
./s3
```

The compiled `s3` executable is excluded from version control using `.gitignore`, ensuring the executable is built from the latest source code.

### Known limitations

The shell does not fully support quoted strings or escaping special characters. In particular, semicolons, pipes and wildcard characters inside quotation marks may still be interpreted as shell syntax.
