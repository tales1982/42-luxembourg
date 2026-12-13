#include "ft_ping.h"

volatile sig_atomic_t	g_stop = 0;

static void	on_sigint(int sig)
{
	(void)sig;
	g_stop = 1;
}

static double	now_s(void)
{
	struct timeval	tv;

	gettimeofday(&tv, NULL);
	return (tv.tv_sec + tv.tv_usec / 1e6);
}

static int	setup_socket(t_ping *p)
{
	int	one;

	one = 1;
	p->sock = socket(AF_INET, SOCK_RAW, IPPROTO_ICMP);
	if (p->sock < 0)
	{
		fprintf(stderr, "ft_ping: socket: %s\n", strerror(errno));
		return (-1);
	}
	if ((p->ttl && setsockopt(p->sock, IPPROTO_IP, IP_TTL,
				&p->ttl, sizeof(p->ttl)) < 0)
		|| (p->tos && setsockopt(p->sock, IPPROTO_IP, IP_TOS,
				&p->tos, sizeof(p->tos)) < 0)
		|| (p->dontroute && setsockopt(p->sock, SOL_SOCKET, SO_DONTROUTE,
				&one, sizeof(one)) < 0))
	{
		fprintf(stderr, "ft_ping: setsockopt: %s\n", strerror(errno));
		return (-1);
	}
	return (0);
}

/* seconds select() may sleep: until next send, linger end or deadline */
static double	wait_time(t_ping *p, double t, double start, double next,
	double last_send)
{
	double	w;

	if (p->count && p->stats.sent >= p->count)
		w = last_send + p->linger - t;
	else
		w = next - t;
	if (p->deadline && start + p->deadline - t < w)
		w = start + p->deadline - t;
	return (w < 0 ? 0 : w);
}

/* returns -1 if a send failed (inetutils then quits without stats) */
static int	ping_loop(t_ping *p)
{
	double			start;
	double			next;
	double			last;
	double			t;
	struct timeval	tv;
	fd_set			fds;

	start = now_s();
	next = start;
	last = start;
	while (p->preload-- > 0 && (!p->count || p->stats.sent < p->count))
		if (send_echo(p) < 0)
			return (-1);
	while (!g_stop)
	{
		t = now_s();
		if (p->count && p->stats.sent >= p->count
			&& (p->stats.received >= p->count || t - last >= p->linger))
			break ;
		/* send the packet due at the deadline itself, like inetutils */
		if ((!p->count || p->stats.sent < p->count) && t >= next)
		{
			if (send_echo(p) < 0)
				return (-1);
			last = t;
			next += p->interval;
			if (next < t)
				next = t;
		}
		if (p->deadline && t - start >= p->deadline)
			break ;
		t = wait_time(p, now_s(), start, next, last);
		tv.tv_sec = (long)t;
		tv.tv_usec = (long)((t - (long)t) * 1e6);
		FD_ZERO(&fds);
		FD_SET(p->sock, &fds);
		if (select(p->sock + 1, &fds, NULL, NULL, &tv) > 0)
			recv_reply(p);
	}
	return (0);
}

int	main(int argc, char **argv)
{
	t_ping	p;
	int		ret;

	memset(&p, 0, sizeof(p));
	ret = parse_args(argc, argv, &p);
	if (ret >= 0)
		return (ret);
	if (resolve_host(&p) != 0 || setup_socket(&p) != 0)
		return (1);
	p.id = getpid() & 0xFFFF;
	signal(SIGINT, on_sigint);
	printf("PING %s (%s): %d data bytes", p.canon, p.ip_str, p.size);
	if (p.verbose)
		printf(", id 0x%04x = %u", p.id, p.id);
	printf("\n");
	fflush(stdout);
	if (ping_loop(&p) < 0)
		return (close(p.sock), 1);
	print_stats(&p);
	close(p.sock);
	return (p.stats.received == 0);
}
