#include "minishell.h"

extern char *external_cmd[MAX_EXTERNAL];
extern int status;

// List of builtin commands
char *builtins[] = {
    "echo",    "printf",   "read",    "cd",     "pwd",   "pushd",  "popd",
    "dirs",    "let",      "eval",    "set",    "unset", "export", "declare",
    "typeset", "readonly", "getopts", "source", "exit",  "exec",   "shopt",
    "caller",  "true",     "type",    "hash",   "bind",  "help", "fg", "bg", "jobs",  NULL};


void extract_external_commands(char **external_cmd)
{

   int fd = open("external_commands.txt", O_RDONLY);

   if (fd == -1)
   {
      perror("open");
      return;
   }

   char ch;
   char cmd[30];
   int i = 0, j = 0;

   // read character by character
   while (read(fd, &ch, 1) > 0)
   {
      if (ch == '\n')
      {
         cmd[j] = '\0';

         // skip empty lines and never go past the 152 entries
         if (j > 0 && i < MAX_EXTERNAL)
         {
            external_cmd[i] = malloc(j + 1);

            if (external_cmd[i] != NULL)
            {
               strcpy(external_cmd[i], cmd);
               i++;
            }
         }

         j = 0;
      }
      else if (ch != '\r' && j < (int)sizeof(cmd) - 1)
      {
         cmd[j++] = ch;
      }
   }

   // last command if the file doesn't end with '\n'
   if (j > 0 && i < MAX_EXTERNAL)
   {
      cmd[j] = '\0';

      external_cmd[i] = malloc(j + 1);

      if (external_cmd[i] != NULL)
      {
         strcpy(external_cmd[i], cmd);
      }
   }

   close(fd);
}


// returns a malloc'd copy of the first word (the caller must free it)
char *get_command(char *input_str)
{
   if (input_str == NULL)
   {
      return NULL;
   }

   // skip leading spaces/tabs
   while (*input_str == ' ' || *input_str == '\t')
   {
      input_str++;
   }

   int len = 0;
   while (input_str[len] != '\0' && input_str[len] != ' ' && input_str[len] != '\t')
   {
      len++;
   }

   char *cmd = malloc(len + 1);

   if (cmd == NULL)
   {
      return NULL;
   }

   memcpy(cmd, input_str, len);
   cmd[len] = '\0';

   return cmd;
}


int check_command_type(char *cmd)
{
   if (cmd == NULL || cmd[0] == '\0')
   {
      return NO_COMMAND;
   }

   // internal command
   for (int i = 0; builtins[i] != NULL; i++)
   {
      if (strcmp(builtins[i], cmd) == 0)
      {
         return BUILTIN;
      }
   }

   // external command
   for (int i = 0; i < MAX_EXTERNAL; i++)
   {
      if (external_cmd[i] != NULL && strcmp(cmd, external_cmd[i]) == 0)
      {
         return EXTERNAL;
      }
   }

   return NO_COMMAND;
}


void execute_internal_commands(char *input_str, Stoped_process **sp)
{
   if (input_str == NULL)
   {
      return;
   }

   // Strip trailing newline or carriage return if present
   input_str[strcspn(input_str, "\r\n")] = '\0';

   // Skip leading spaces/tabs
   while (*input_str == ' ' || *input_str == '\t')
   {
      input_str++;
   }

   // Aftre the leading space nothing
   if (*input_str == '\0')
   {
      return;
   }

   // 1. cd [directory]
   if (strcmp(input_str, "cd") == 0 || strncmp(input_str, "cd ", 3) == 0)
   {
      char *target = input_str + 2;

      while (*target == ' ' || *target == '\t')
      {
         target++;
      }

      // Default to HOME if no path is given
      if (*target == '\0')
      {
         target = getenv("HOME");
         if (target == NULL)
         {
            fprintf(stderr, "cd: HOME not set\n");
            status = 1;
            return;
         }
      }

      // change the current directory
      status = (chdir(target) != 0);
      if (status)
      {
         perror("cd");
      }
   }

   // 2. pwd - current directory path
   else if (strcmp(input_str, "pwd") == 0)
   {
      char buf[PATH_MAX];
      if (getcwd(buf, sizeof(buf)) != NULL)
      {
         printf("%s\n", buf);
         status = 0;
      }
      else
      {
         perror("pwd");
         status = 1;
      }
   }

   // 3. exit
   else if (strcmp(input_str, "exit") == 0)
   {
      kill_stopped_jobs(sp);
      exit(0);
   }

   // 4. echo $$ - pid of the shell
   else if (strcmp(input_str, "echo $$") == 0)
   {
      printf("%d\n", getpid());
   }

   // 5. echo $? - exit status of the last foreground command
   else if (strcmp(input_str, "echo $?") == 0)
   {
      printf("%d\n", status);
   }

   // 6. echo $SHELL - path of the current shell
   else if (strcmp(input_str, "echo $SHELL") == 0)
   {
      const char *shell = getenv("SHELL");
      printf("%s\n", shell != NULL ? shell : "");
   }

   // 7. echo text
   else if (strcmp(input_str, "echo") == 0)
   {
      printf("\n");
      status = 0;
   }
   else if (strncmp(input_str, "echo ", 5) == 0)
   {
      printf("%s\n", input_str + 5);
      status = 0;
   }

   // 8. true
   else if (strcmp(input_str, "true") == 0)
   {
      status = 0;
   }

   // 9. jobs - list the stopped jobs
   else if (strcmp(input_str, "jobs") == 0)
   {
      display_list(sp);
   }

   // 10. fg - bring the latest stopped job to the foreground
   else if (strcmp(input_str, "fg") == 0)
   {
      if (sp == NULL || *sp == NULL)
      {
         fprintf(stderr, "bash: fg: current: no such job\n");
         return;
      }

      char cmd[INPUT_SIZE];
      pid_t target_pid = (*sp)->pid;
      snprintf(cmd, sizeof(cmd), "%s", (*sp)->cmd);

      // take it off the list first; it is added again if it stops again
      delete_first(sp);

      // print the process name
      printf("%s\n", cmd);
      fflush(stdout);

      // Resume the process in the foreground
      wait_foreground(target_pid, cmd, sp, 1);
   }

   // 11. bg - continue the latest stopped job in the background
   else if (strcmp(input_str, "bg") == 0)
   {
      if (sp == NULL || *sp == NULL)
      {
         fprintf(stderr, "bash: bg: current: no such job\n");
         return;
      }

      pid_t target_pid = (*sp)->pid;

      printf("[%d] %s &\n", (int)target_pid, (*sp)->cmd);
      fflush(stdout);

      // negative pid = every process of the job
      if (kill(-target_pid, SIGCONT) < 0)
      {
         perror("kill (SIGCONT)");
      }

      delete_first(sp);
   }

   // other builtins in the list are not implemented
   else
   {
      char *name = get_command(input_str);
      fprintf(stderr, "minishell: %s: builtin not supported\n", name != NULL ? name : "");
      free(name);
      status = 1;
   }
}


static int split_tokens(char *input_str, char *tokens[], int max_tokens)
{
   int count = 0;
   input_str[strcspn(input_str, "\r\n")] = '\0';

   char *tok = strtok(input_str, " \t");
   while (tok != NULL && count < max_tokens - 1)
   {
      tokens[count++] = tok;
      tok = strtok(NULL, " \t");
   }
   tokens[count] = NULL;
   return count;
}


// runs in a child of the shell and never returns
void execute_external_commands(char *input_str)
{
   if (input_str == NULL)
   {
      _exit(1);
   }

   char *argv[MAX_TOKENS];
   int argc = split_tokens(input_str, argv, MAX_TOKENS);

   // Empty command
   if (argc == 0)
   {
      _exit(0);
   }

   // Search pipe is present or not
   int pipe_flag = 0;
   for (int i = 0; i < argc; i++)
   {
      if (strcmp(argv[i], "|") == 0)
      {
         pipe_flag = 1;
         break;
      }
   }

   // without pipe command
   if (!pipe_flag)
   {
      // scan_input already forked, so run the command directly
      execvp(argv[0], argv);

      // only reached if execvp fails
      perror(argv[0]);
      _exit(127);
   }

   // with pipe command

   // a pipe at the start or end, or two pipes in a row, is a syntax error
   if (strcmp(argv[0], "|") == 0 || strcmp(argv[argc - 1], "|") == 0)
   {
      fprintf(stderr, "minishell: syntax error near unexpected token `|'\n");
      _exit(2);
   }
   for (int i = 1; i < argc; i++)
   {
      if (strcmp(argv[i], "|") == 0 && strcmp(argv[i - 1], "|") == 0)
      {
         fprintf(stderr, "minishell: syntax error near unexpected token `|'\n");
         _exit(2);
      }
   }

   int cmd_start[MAX_TOKENS];
   int num_cmds = 0;
   cmd_start[num_cmds++] = 0;

   // Split argv at "|" by replacing "|" with NULL
   for (int i = 0; i < argc; i++)
   {
      if (strcmp(argv[i], "|") == 0)
      {
         argv[i] = NULL;
         cmd_start[num_cmds++] = i + 1;
      }
   }

   int prev_read = -1;
   pid_t last_pid = -1;

   // one child per command
   for (int i = 0; i < num_cmds; i++)
   {
      int fd[2];

      if (i < num_cmds - 1 && pipe(fd) == -1)
      {
         perror("pipe");
         _exit(1);
      }

      pid_t pid = fork();
      if (pid < 0)
      {
         perror("fork");
         _exit(1);
      }

      if (pid == 0)
      {
         // Connect previous pipe to stdin
         if (prev_read != -1)
         {
            dup2(prev_read, STDIN_FILENO);
            close(prev_read);
         }

         // Connect stdout to next pipe
         if (i < num_cmds - 1)
         {
            close(fd[0]);
            dup2(fd[1], STDOUT_FILENO);
            close(fd[1]);
         }

         execvp(argv[cmd_start[i]], &argv[cmd_start[i]]);
         perror(argv[cmd_start[i]]);
         _exit(127);
      }

      last_pid = pid;

      // Parent cleanup
      if (prev_read != -1)
      {
         close(prev_read);
      }

      // Save next pipe
      if (i < num_cmds - 1)
      {
         close(fd[1]);
         prev_read = fd[0];
      }
   }

   // wait for all children; the exit status is the status of the last command
   int last_status = 1;
   for (int i = 0; i < num_cmds; i++)
   {
      int st = 0;
      pid_t done = wait(&st);

      if (done == last_pid)
      {
         if (WIFEXITED(st))
         {
            last_status = WEXITSTATUS(st);
         }
         else if (WIFSIGNALED(st))
         {
            last_status = 128 + WTERMSIG(st);
         }
      }
   }

   _exit(last_status);
}
