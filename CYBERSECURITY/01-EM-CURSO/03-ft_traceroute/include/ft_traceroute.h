#ifndef FT_TRACEROUTE_H
# define FT_TRACEROUTE_H

# include <stdio.h>
# include <stdlib.h>
# include <string.h>
# include <unistd.h>
# include <errno.h>
# include <netdb.h>
# include <sys/select.h>
# include <sys/socket.h>
# include <sys/time.h>
# include <arpa/inet.h>
# include <netinet/in.h>
# include <netinet/ip.h>
# include <netinet/ip_icmp.h>
# include <netinet/udp.h>

# define TR_DATA_LEN 32
# define TR_MAX_QUERIES 10

typedef struct s_probe
{
	struct timeval	sent;
	double			rtt;
	struct in_addr	from;
	const char		*err;
	int				done;
}	t_probe;

typedef struct s_tr
{
	char				*host;
	struct sockaddr_in	dst;
	int					first_ttl;
	int					max_ttl;
	int					nqueries;
	int					port;
	double				wait;
	int					numeric;
	int					resolve;
	int					udp;
	int					icmp;
	unsigned short		sport;
	t_probe				probes[TR_MAX_QUERIES];
}	t_tr;

/* args.c */
int		parse_args(int argc, char **argv, t_tr *t);

/* trace.c */
int		trace(t_tr *t);

#endif
