#include "ft_ping.h"

unsigned short	checksum(void *data, int len)
{
	unsigned short	*ptr;
	unsigned int	sum;

	ptr = data;
	sum = 0;
	while (len > 1)
	{
		sum += *ptr++;
		len -= 2;
	}
	if (len == 1)
		sum += *(unsigned char *)ptr;
	sum = (sum >> 16) + (sum & 0xFFFF);
	sum += (sum >> 16);
	return ((unsigned short)~sum);
}

int	send_echo(t_ping *p)
{
	static unsigned char	buf[sizeof(struct icmphdr) + PING_MAX_DATA];
	struct icmphdr			*h;
	unsigned char			*data;
	struct timeval			tv;
	int						i;

	h = (struct icmphdr *)buf;
	data = buf + sizeof(*h);
	memset(h, 0, sizeof(*h));
	h->type = ICMP_ECHO;
	h->un.echo.id = htons(p->id);
	h->un.echo.sequence = htons(p->seq++);
	i = -1;
	while (++i < p->size)
		data[i] = p->pattern_len ? p->pattern[i % p->pattern_len] : i;
	if (p->size >= (int)sizeof(tv))
	{
		gettimeofday(&tv, NULL);
		memcpy(data, &tv, sizeof(tv));
	}
	h->checksum = checksum(buf, sizeof(*h) + p->size);
	p->stats.sent++;
	if (sendto(p->sock, buf, sizeof(*h) + p->size, 0,
			(struct sockaddr *)&p->addr, sizeof(p->addr)) < 0)
	{
		fprintf(stderr, "ft_ping: sending packet: %s\n", strerror(errno));
		return (-1);
	}
	if (p->flood && !p->quiet)
		write(1, ".", 1);
	return (0);
}
