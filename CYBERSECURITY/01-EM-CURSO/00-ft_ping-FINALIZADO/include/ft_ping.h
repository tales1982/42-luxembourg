#ifndef FT_PING_H
# define FT_PING_H

# include <stdio.h>
# include <stdlib.h>
# include <string.h>
# include <unistd.h>
# include <signal.h>
# include <errno.h>
# include <getopt.h>
# include <sys/select.h>
# include <math.h>
# include <netdb.h>
# include <sys/socket.h>
# include <sys/time.h>
# include <arpa/inet.h>
# include <netinet/in.h>
# include <netinet/ip.h>
# include <netinet/ip_icmp.h>

# define PING_DATA_LEN 56
# define PING_MAX_DATA 65399
# define PING_PATTERN_MAX 16

typedef struct s_stats
{
	long	sent;
	long	received;
	double	min;
	double	max;
	double	sum;
	double	sum_sq;
}	t_stats;

typedef struct s_ping
{
	int					verbose;
	int					quiet;
	int					flood;
	int					dontroute;
	long				count;
	double				interval;
	int					interval_set;
	int					ttl;
	int					tos;
	long				deadline;
	long				linger;
	long				preload;
	int					size;
	unsigned char		pattern[PING_PATTERN_MAX];
	int					pattern_len;
	char				*host;
	char				canon[256];
	char				ip_str[INET_ADDRSTRLEN];
	struct sockaddr_in	addr;
	int					sock;
	unsigned short		id;
	unsigned short		seq;
	t_stats				stats;
}	t_ping;

extern volatile sig_atomic_t	g_stop;

/* args.c */
int				parse_args(int argc, char **argv, t_ping *p);
void			print_usage(void);

/* resolve.c */
int				resolve_host(t_ping *p);

/* packet.c */
unsigned short	checksum(void *data, int len);
int				send_echo(t_ping *p);

/* recv.c */
int				recv_reply(t_ping *p);

/* stats.c */
void			stats_add(t_stats *s, double rtt);
void			print_stats(t_ping *p);

#endif
