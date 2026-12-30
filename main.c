#include "minishell.h"

int main()
{
   system("clear");

   char prompt[PROMPT_SIZE] = "minishell$: ";
   char input_str[INPUT_SIZE];

   // scan_input runs the shell loop and never returns
   scan_input(prompt, input_str);

   return 0;
}
