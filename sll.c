#include "minishell.h"

int insert_first(char *cmd, pid_t pid, Stoped_process **sp)
{
   if (sp == NULL || cmd == NULL)
   {
      return FAILURE;
   }

   Stoped_process *new_node = malloc(sizeof(*new_node));
   if (new_node == NULL)
   {
      return FAILURE;
   }

   new_node->pid = pid;
   snprintf(new_node->cmd, sizeof(new_node->cmd), "%s", cmd);
   new_node->link = *sp;
   *sp = new_node;

   return SUCCESS;
}


int delete_first(Stoped_process **sp)
{
   if (sp == NULL || *sp == NULL)
   {
      return FAILURE;
   }

   Stoped_process *temp = *sp;
   *sp = temp->link;
   free(temp);

   return SUCCESS;
}


int display_list(Stoped_process **sp)
{
   if (sp == NULL)
   {
      return FAILURE;
   }

   Stoped_process *temp = *sp;
   int i = 1;
   while (temp != NULL)
   {
      printf("[%d]   %-10d Stopped    %s\n", i++, (int)temp->pid, temp->cmd);
      temp = temp->link;
   }

   return SUCCESS;
}


// end every stopped job so none is left behind when the shell exits
void kill_stopped_jobs(Stoped_process **sp)
{
   if (sp == NULL)
   {
      return;
   }

   while (*sp != NULL)
   {
      // SIGHUP ends the job; SIGCONT lets a stopped job receive it
      kill(-(*sp)->pid, SIGHUP);

      // Wake the stopped process and terminate it
      kill(-(*sp)->pid, SIGCONT);
      delete_first(sp);
   }
}
