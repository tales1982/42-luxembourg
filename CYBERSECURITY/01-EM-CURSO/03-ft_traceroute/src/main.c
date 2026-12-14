#include "ft_traceroute.h"

static int	resolve(t_tr *t)
{
	struct addrinfo	hints;
	struct addrinfo	*res;
	int				err;

	memset(&hints, 0, sizeof(hints));
	hints.ai_family = AF_INET;
	hints.ai_socktype = SOCK_DGRAM;
	err = getaddrinfo(t->host, NULL, &hints, &res);
	if (err)
	{
		fprintf(stderr, "%s: %s\nCannot handle \"host\" cmdline arg `%s' on"
			" position 1 (argc 1)\n", t->host, gai_strerror(err), t->host);
		return (-1);
	}
	memcpy(&t->dst, res->ai_addr, sizeof(t->dst));
	freeaddrinfo(res);
	return (0);
}

/* UDP socket sends the probes, raw ICMP socket reads the answers */
static int	open_sockets(t_tr *t)
{
	struct sockaddr_in	src;

	t->icmp = socket(AF_INET, SOCK_RAW, IPPROTO_ICMP);
	if (t->icmp < 0)
		return (fprintf(stderr, "ft_traceroute: socket: %s\n",
				strerror(errno)), -1);
	t->udp = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
	if (t->udp < 0)
		return (fprintf(stderr, "ft_traceroute: socket: %s\n",
				strerror(errno)), -1);
	/* fixed source port so ICMP answers can be matched to us */
	memset(&src, 0, sizeof(src));
	src.sin_family = AF_INET;
	t->sport = (getpid() & 0x7fff) | 0x8000;
	src.sin_port = htons(t->sport);
	if (bind(t->udp, (struct sockaddr *)&src, sizeof(src)) < 0)
		return (fprintf(stderr, "ft_traceroute: bind: %s\n",
				strerror(errno)), -1);
	return (0);
}

int	main(int argc, char **argv)
{
	t_tr	t;
	int		ret;

	memset(&t, 0, sizeof(t));
	t.first_ttl = 1;
	t.max_ttl = 30;
	t.nqueries = 3;
	t.port = 33434;
	t.wait = 5.0;
	t.udp = -1;
	t.icmp = -1;
	ret = parse_args(argc, argv, &t);
	if (ret >= 0)
		return (ret);
	if (resolve(&t) < 0)
		return (2);
	ret = 1;
	if (open_sockets(&t) == 0)
	{
		printf("traceroute to %s (%s), %d hops max, %d byte packets",
			t.host, inet_ntoa(t.dst.sin_addr), t.max_ttl,
			(int)(sizeof(struct ip) + sizeof(struct udphdr) + TR_DATA_LEN));
		ret = trace(&t);
	}
	if (t.udp >= 0)
		close(t.udp);
	if (t.icmp >= 0)
		close(t.icmp);
	return (ret);
}
