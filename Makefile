SRC := $(wildcard *.c)
OBJ := $(SRC:.c=.o)

./minishell : $(OBJ)
	gcc -o $@ $^

clean:
	rm -f *.o ./minishell
