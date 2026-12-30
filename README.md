# Minishell

A small Unix shell written in C for Linux. It runs built-in and external commands, supports pipes and provides basic job control.

## Features

- Built-in commands: `cd`, `pwd`, `echo`, `true`, `exit`, `jobs`, `fg`, `bg`
- Special variables: `echo $$`, `echo $?`, `echo $SHELL`
- External commands run with `fork()` and `execvp()`
- Multiple pipes, for example `ls | grep .c`
- `Ctrl+C` interrupts and `Ctrl+Z` stops the foreground job, not the shell
- `Ctrl+D` exits the shell
- Custom prompt using `PS1=`
- Finished background jobs are reaped, so they do not remain as zombies

## Build and run

```bash
git clone <repository-url>
cd <repository-folder>
make
./minishell
```

Run the shell from the project folder, because it reads `external_commands.txt` from the current directory at startup.

## Example

```text
minishell$: PS1=myshell>
myshell>sleep 100
^Z
[4321]+ Stopped    sleep 100
myshell>jobs
[1]   4321       Stopped    sleep 100
myshell>fg
sleep 100
```

## Project structure

| File | Purpose |
|------|---------|
| `main.c` | Program entry point |
| `scan_input.c` | Input loop, signal handling and foreground job control |
| `commands.c` | Command classification, built-ins, external commands and pipes |
| `sll.c` | Linked list of stopped jobs |
| `minishell.h` | Shared macros, types and prototypes |
| `external_commands.txt` | List of recognised external commands |

## Concepts used

Process creation, process groups, terminal control, signals, pipes, file descriptor duplication, file I/O and singly linked lists.

## Limitations

- No I/O redirection (`>`, `<`), quoting or general variable expansion
- Commands cannot be started in the background with `&`
- Pipelines must start with an external command, and built-ins are not supported inside them
- The first command must be listed in `external_commands.txt`
- `fg` and `bg` act only on the most recently stopped job

## Author

Wilson H
