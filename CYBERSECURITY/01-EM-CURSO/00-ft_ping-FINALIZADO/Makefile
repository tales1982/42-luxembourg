NAME    = ft_ping
CC      = cc
CFLAGS  = -Wall -Wextra -Werror -Iinclude
LDFLAGS = -lm

SRCS    = src/main.c src/args.c src/resolve.c src/packet.c src/recv.c src/stats.c
OBJS    = $(SRCS:src/%.c=obj/%.o)

all: $(NAME)

$(NAME): $(OBJS)
	$(CC) $(CFLAGS) $(OBJS) -o $(NAME) $(LDFLAGS)

obj/%.o: src/%.c include/ft_ping.h
	@mkdir -p obj
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -rf obj

fclean: clean
	rm -f $(NAME)

re: fclean all

.PHONY: all clean fclean re
