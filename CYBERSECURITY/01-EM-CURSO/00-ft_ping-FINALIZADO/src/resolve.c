#include "ft_ping.h"

int	resolve_host(t_ping *p)
{
	struct addrinfo	hints;
	struct addrinfo	*res;

	memset(&hints, 0, sizeof(hints));
	hints.ai_family = AF_INET;
	hints.ai_socktype = SOCK_RAW;
	hints.ai_protocol = IPPROTO_ICMP;
	hints.ai_flags = AI_CANONNAME;
	if (getaddrinfo(p->host, NULL, &hints, &res) != 0)
	{
		fprintf(stderr, "ft_ping: unknown host\n");
		return (-1);
	}
	memcpy(&p->addr, res->ai_addr, sizeof(p->addr));
	inet_ntop(AF_INET, &p->addr.sin_addr, p->ip_str, sizeof(p->ip_str));
	snprintf(p->canon, sizeof(p->canon), "%s",
		res->ai_canonname ? res->ai_canonname : p->host);
	freeaddrinfo(res);
	return (0);
}
