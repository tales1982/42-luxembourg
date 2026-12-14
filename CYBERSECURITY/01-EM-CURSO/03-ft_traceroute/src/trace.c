#include "ft_traceroute.h"

static double	elapsed_ms(struct timeval *from)
{
	struct timeval	now;

	gettimeofday(&now, NULL);
	return ((now.tv_sec - from->tv_sec) * 1000.0
		+ (now.tv_usec - from->tv_usec) / 1000.0);
}

static const char	*unreach_str(int code)
{
	static char	buf[8];

	if (code == ICMP_PORT_UNREACH)
		return (NULL);
	if (code == ICMP_NET_UNREACH)
		return ("!N");
	if (code == ICMP_HOST_UNREACH)
		return ("!H");
	if (code == ICMP_PROT_UNREACH)
		return ("!P");
	if (code == ICMP_FRAG_NEEDED)
		return ("!F");
	if (code == ICMP_SR_FAILED)
		return ("!S");
	if (code == ICMP_PKT_FILTERED)
		return ("!X");
	snprintf(buf, sizeof(buf), "!<%d>", code);
	return (buf);
}

/* reads one ICMP packet; returns 1 if it answered one of this hop's probes */
static int	recv_one(t_tr *t, int base, int *final)
{
	unsigned char		buf[512];
	struct sockaddr_in	from;
	socklen_t			len;
	ssize_t				n;
	struct ip			*ip;
	struct icmp			*icmp;
	struct ip			*in;
	struct udphdr		*udp;
	unsigned short		idx;
	t_probe				*pb;

	len = sizeof(from);
	n = recvfrom(t->icmp, buf, sizeof(buf), 0, (struct sockaddr *)&from, &len);
	if (n < (ssize_t)sizeof(struct ip))
		return (0);
	ip = (struct ip *)buf;
	icmp = (struct icmp *)(buf + ip->ip_hl * 4);
	in = (struct ip *)(buf + ip->ip_hl * 4 + 8);
	if (n < ip->ip_hl * 4 + 8 + (ssize_t)sizeof(struct ip)
		|| n < ip->ip_hl * 4 + 8 + in->ip_hl * 4 + 8)
		return (0);
	udp = (struct udphdr *)((unsigned char *)in + in->ip_hl * 4);
	if ((icmp->icmp_type != ICMP_TIMXCEED && icmp->icmp_type != ICMP_UNREACH)
		|| in->ip_p != IPPROTO_UDP
		|| in->ip_dst.s_addr != t->dst.sin_addr.s_addr
		|| ntohs(udp->uh_sport) != t->sport)
		return (0);
	idx = (unsigned short)(ntohs(udp->uh_dport) - base);
	if (idx >= t->nqueries || t->probes[idx].done)
		return (0);
	pb = &t->probes[idx];
	pb->rtt = elapsed_ms(&pb->sent);
	pb->from = from.sin_addr;
	pb->done = 1;
	if (icmp->icmp_type == ICMP_UNREACH)
	{
		*final = 1;
		pb->err = unreach_str(icmp->icmp_code);
	}
	return (1);
}

static int	send_probes(t_tr *t, int ttl, int base)
{
	char	data[TR_DATA_LEN];
	int		i;

	memset(data, 0, sizeof(data));
	memset(t->probes, 0, sizeof(t->probes));
	if (setsockopt(t->udp, IPPROTO_IP, IP_TTL, &ttl, sizeof(ttl)) < 0)
		return (fprintf(stderr, "setsockopt: %s\n", strerror(errno)), -1);
	i = -1;
	while (++i < t->nqueries)
	{
		t->dst.sin_port = htons((unsigned short)(base + i));
		gettimeofday(&t->probes[i].sent, NULL);
		if (sendto(t->udp, data, sizeof(data), 0,
				(struct sockaddr *)&t->dst, sizeof(t->dst)) < 0)
			return (fprintf(stderr, "send: %s\n", strerror(errno)), -1);
	}
	return (0);
}

/* waits until every probe answered or `wait` seconds passed */
static void	collect(t_tr *t, int base, int *final)
{
	struct timeval	tv;
	fd_set			fds;
	double			left;
	int				pending;

	pending = t->nqueries;
	while (pending > 0)
	{
		left = t->wait - elapsed_ms(&t->probes[0].sent) / 1000.0;
		if (left <= 0)
			break ;
		tv.tv_sec = (long)left;
		tv.tv_usec = (long)((left - (long)left) * 1e6);
		FD_ZERO(&fds);
		FD_SET(t->icmp, &fds);
		if (select(t->icmp + 1, &fds, NULL, NULL, &tv) > 0)
			pending -= recv_one(t, base, final);
	}
}

/* "name (ip)"; name is the ip itself unless -R found a PTR record */
static void	print_addr(t_tr *t, struct in_addr addr)
{
	struct hostent	*h;

	if (t->numeric)
	{
		printf(" %s", inet_ntoa(addr));
		return ;
	}
	h = NULL;
	if (t->resolve)
		h = gethostbyaddr(&addr, sizeof(addr), AF_INET);
	if (h && h->h_name)
		printf(" %s", h->h_name);
	else
		printf(" %s", inet_ntoa(addr));
	printf(" (%s)", inet_ntoa(addr));
}

/* same layout as traceroute 2.x: address printed when it changes */
static void	print_hop(t_tr *t, int ttl)
{
	struct in_addr	last;
	int				i;

	printf("\n%2d ", ttl);
	last.s_addr = 0;
	i = -1;
	while (++i < t->nqueries)
	{
		if (!t->probes[i].done)
		{
			printf(" *");
			continue ;
		}
		if (!last.s_addr || last.s_addr != t->probes[i].from.s_addr)
			print_addr(t, t->probes[i].from);
		last = t->probes[i].from;
		printf("  %.3f ms", t->probes[i].rtt);
		if (t->probes[i].err)
			printf(" %s", t->probes[i].err);
	}
	fflush(stdout);
}

int	trace(t_tr *t)
{
	int	ttl;
	int	base;
	int	final;

	final = 0;
	ttl = t->first_ttl;
	while (ttl <= t->max_ttl && !final)
	{
		base = t->port + (ttl - 1) * t->nqueries;
		if (send_probes(t, ttl, base) < 0)
			return (printf("\n"), 1);
		collect(t, base, &final);
		print_hop(t, ttl);
		ttl++;
	}
	printf("\n");
	return (0);
}
