NAME    = ft_traceroute
CC      = cc
CFLAGS  = -Wall -Wextra -Werror -Iinclude

SRCS    = src/main.c src/args.c src/trace.c
OBJS    = $(SRCS:src/%.c=obj/%.o)

all: $(NAME)

$(NAME): $(OBJS)
	$(CC) $(CFLAGS) $(OBJS) -o $(NAME)

obj/%.o: src/%.c include/ft_traceroute.h
	@mkdir -p obj
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -rf obj

fclean: clean
	rm -f $(NAME)

re: fclean all

.PHONY: all clean fclean re
