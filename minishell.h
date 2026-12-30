#ifndef MINISHELL_H
#define MINISHELL_H

#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

#define BUILTIN 1
#define EXTERNAL 2
#define NO_COMMAND 3
#define SUCCESS -1
#define FAILURE -2
#define MAX_TOKENS 128
#define MAX_EXTERNAL 152
#define INPUT_SIZE 256
#define PROMPT_SIZE 30

#define ANSI_COLOR_RED "\x1b[31m"
#define ANSI_COLOR_GREEN "\x1b[32m"
#define ANSI_COLOR_YELLOW "\x1b[33m"
#define ANSI_COLOR_BLUE "\x1b[34m"
#define ANSI_COLOR_MAGENTA "\x1b[35m"
#define ANSI_COLOR_CYAN "\x1b[36m"
#define ANSI_COLOR_RESET "\x1b[0m"

typedef struct Stoped_process
{
   pid_t pid;
   char cmd[INPUT_SIZE];
   struct Stoped_process *link;
} Stoped_process;

void scan_input(char *prompt, char *input_str);
char *get_command(char *input_str);

int insert_first(char *cmd, pid_t pid, Stoped_process **sp);
int delete_first(Stoped_process **sp);
int display_list(Stoped_process **sp);
void kill_stopped_jobs(Stoped_process **sp);

int check_command_type(char *command);
void execute_internal_commands(char *input_str, Stoped_process **sp);
void execute_external_commands(char *input_str);
void wait_foreground(pid_t child, char *cmd, Stoped_process **sp, int resume);
void signal_handler(int sig_num);
void extract_external_commands(char **external_cmd);

#endif
