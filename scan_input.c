#include "minishell.h"

// the 152 external commands read from external_commands.txt
char *external_cmd[MAX_EXTERNAL];

// exit status of the last foreground command (shown by echo $?)
int status;

// process group of the shell itself
static pid_t shell_pgid = 0;

// stopped jobs, newest first
static Stoped_process *sp = NULL;

// only called when the shell is at the prompt, because every job runs in its
// own process group and Ctrl+C / Ctrl+Z are delivered only to the foreground group
void signal_handler(int signum)
{
   if (signum == SIGINT || signum == SIGTSTP)
   {
      (void)write(STDOUT_FILENO, "\n", 1);
   }
}


static void install_shell_signals(void)
{
   struct sigaction sa;

   // Initialize all members to zero
   memset(&sa, 0, sizeof(sa));

   sa.sa_handler = signal_handler;
   sigaction(SIGINT, &sa, NULL);
   sigaction(SIGTSTP, &sa, NULL);

   // ignore these signal
   // needed so tcsetpgrp() works while the shell is in the background group
   signal(SIGTTOU, SIG_IGN);
   signal(SIGTTIN, SIG_IGN);

   shell_pgid = getpgrp();
}


// collect finished background jobs so they do not stay as zombies
static void reap_background(void)
{
   // wait for child process to finish
   while (waitpid(-1, NULL, WNOHANG) > 0)
   {
   }
}


// run a job in the foreground until it ends or stops
// resume = 1 when the job was stopped earlier (used by fg)
void wait_foreground(pid_t child, char *cmd, Stoped_process **sp_list, int resume)
{
   int st = 0;
   pid_t ret;

   // give the terminal to the job's process group
   (void)tcsetpgrp(STDIN_FILENO, child);

   // continue every process of the job (a pipeline has more than one)
   if (resume)
   {
      kill(-child, SIGCONT);
   }

   // retry if a signal interrupts the wait
   do
   {
      ret = waitpid(child, &st, WUNTRACED);
   } while (ret == -1 && errno == EINTR);

   // take the terminal back
   (void)tcsetpgrp(STDIN_FILENO, shell_pgid);

   if (ret == -1)
   {
      return;
   }

   if (WIFEXITED(st))
   {
      status = WEXITSTATUS(st);
   }
   else if (WIFSIGNALED(st))
   {
      status = 128 + WTERMSIG(st);
      if (WTERMSIG(st) == SIGINT)
      {
         printf("\n");
      }
   }
   else if (WIFSTOPPED(st))
   {
      status = 128 + WSTOPSIG(st);
      printf("\n[%d]+ Stopped    %s\n", (int)child, cmd);

      if (insert_first(cmd, child, sp_list) == FAILURE)
      {
         fprintf(stderr, "Error: insert first\n");
      }
   }
}


void scan_input(char *prompt, char *input_str)
{
   install_shell_signals();
   extract_external_commands(external_cmd);

   while (1)
   {
      reap_background();

      printf("%s", prompt);
      fflush(stdout);

      if (fgets(input_str, INPUT_SIZE, stdin) == NULL)
      {
         // Ctrl+D
         if (feof(stdin))
         {
            printf("exit\n");
            kill_stopped_jobs(&sp);
            exit(0);
         }

         // interrupted by Ctrl+C / Ctrl+Z at the prompt
         clearerr(stdin);
         continue;
      }

      // line too long: throw away the rest of it
      if (strlen(input_str) == INPUT_SIZE - 1 && input_str[INPUT_SIZE - 2] != '\n')
      {
         int c;
         // Remove the extra char upto \n or EOF
         while ((c = getchar()) != '\n' && c != EOF)
         {
         }
         fprintf(stderr, "Error: command too long\n");
         continue;
      }

      // empty line
      input_str[strcspn(input_str, "\n")] = '\0';
      if (input_str[0] == '\0')
      {
         continue;
      }

      // PS1= changes the prompt
      if (strncmp(input_str, "PS1=", 4) == 0)
      {

         for (int i = 4; input_str[i] != '\0'; i++)
         {
            if(input_str[i] == ' ')
            {
               fprintf(stderr, "Error: Invalid PS1 value\n");
            }
         }

         const char *val = input_str + 4;
         if (*val == '\0' || *val == ' ')
         {
            fprintf(stderr, "Error: Invalid PS1 value\n");
         }
         else
         {
            strncpy(prompt, val, PROMPT_SIZE - 1);
            prompt[PROMPT_SIZE - 1] = '\0';
         }
         continue;
      }

      char *cmd = get_command(input_str);
      int ret = check_command_type(cmd);
      free(cmd);

      if (ret == BUILTIN)
      {
         execute_internal_commands(input_str, &sp);
      }
      else if (ret == EXTERNAL)
      {
         pid_t child = fork();

         // Child
         if (child == 0)
         {
            // Create a new process group
            // own process group, so Ctrl+C / Ctrl+Z reach only this job
            setpgid(0, 0);

            // Give terminal control to the child process
            (void) tcsetpgrp(STDIN_FILENO, getpid());

            // Restore default signal behavior
            signal(SIGINT, SIG_DFL);
            signal(SIGTSTP, SIG_DFL);
            signal(SIGTTIN, SIG_DFL);
            signal(SIGTTOU, SIG_DFL);

            execute_external_commands(input_str);
            _exit(EXIT_FAILURE);
         }
         // Parent
         else if (child > 0)
         {
            // set it in the parent too, to avoid a race with the child
            setpgid(child, child);
            wait_foreground(child, input_str, &sp, 0);
         }
         else
         {
            perror("fork");
         }
      }
      else
      {
         fprintf(stderr, "Error: No command\n");
      }
   }
}
