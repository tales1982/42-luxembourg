#include "ft_ping.h"

static const char	*icmp_err_str(int type, int code)
{
	static const char	*unreach[] = {"Destination Net Unreachable",
		"Destination Host Unreachable", "Destination Protocol Unreachable",
		"Destination Port Unreachable", "Fragmentation needed and DF set",
		"Source Route Failed", "Network Unknown", "Host Unknown",
		"Host Isolated", "Destination Network Prohibited",
		"Destination Host Prohibited", "Network Unreachable for TOS",
		"Host Unreachable for TOS", "Packet Filtered",
		"Precedence Violation", "Precedence Cutoff"};

	if (type == ICMP_DEST_UNREACH)
		return (code >= 0 && code < 16 ? unreach[code] : "Dest Unreachable");
	if (type == ICMP_TIME_EXCEEDED)
		return (code ? "Frag reassembly time exceeded" : "Time to live exceeded");
	if (type == ICMP_SOURCE_QUENCH)
		return ("Source Quench");
	if (type == ICMP_REDIRECT)
		return ("Redirect");
	if (type == ICMP_PARAMETERPROB)
		return ("Parameter problem");
	return ("Bad ICMP type");
}

/* -v: dump the original IP header + ICMP header quoted in the error */
static void	dump_original(struct ip *ip, struct icmp *icp)
{
	unsigned char	*cp;
	int				hlen;
	int				i;

	cp = (unsigned char *)ip;
	hlen = ip->ip_hl * 4;
	printf("IP Hdr Dump:\n ");
	i = -1;
	while (++i < hlen)
		printf("%02x%s", cp[i], (i % 2) ? " " : "");
	printf("\nVr HL TOS  Len   ID Flg  off TTL Pro  cks      Src\tDst\tData\n");
	printf(" %1x  %1x  %02x %04x %04x", ip->ip_v, ip->ip_hl, ip->ip_tos,
		ntohs(ip->ip_len), ntohs(ip->ip_id));
	printf("   %1x %04x", (ntohs(ip->ip_off) & 0xe000) >> 13,
		ntohs(ip->ip_off) & 0x1fff);
	printf("  %02x  %02x %04x", ip->ip_ttl, ip->ip_p, ntohs(ip->ip_sum));
	printf(" %s ", inet_ntoa(ip->ip_src));
	printf(" %s ", inet_ntoa(ip->ip_dst));
	i = 19;
	while (++i < hlen)
		printf("%02x", cp[i]);
	printf("\nICMP: type %u, code %u, size %u, id 0x%04x, seq 0x%04x\n",
		icp->icmp_type, icp->icmp_code, ntohs(ip->ip_len) - ip->ip_hl * 4,
		ntohs(icp->icmp_id), ntohs(icp->icmp_seq));
}

static int	on_echo_reply(t_ping *p, struct ip *ip, struct icmp *icp, int len)
{
	struct timeval	now;
	struct timeval	sent;
	double			rtt;
	int				timed;

	if (ntohs(icp->icmp_id) != p->id)
		return (0);
	timed = p->size >= (int)sizeof(sent) && len >= 8 + (int)sizeof(sent);
	rtt = 0;
	if (timed)
	{
		gettimeofday(&now, NULL);
		memcpy(&sent, icp->icmp_data, sizeof(sent));
		rtt = (now.tv_sec - sent.tv_sec) * 1000.0
			+ (now.tv_usec - sent.tv_usec) / 1000.0;
		stats_add(&p->stats, rtt);
	}
	else
		p->stats.received++;
	if (p->flood && !p->quiet)
		write(1, "\b", 1);
	else if (!p->quiet)
	{
		printf("%d bytes from %s: icmp_seq=%u ttl=%d", len,
			inet_ntoa(ip->ip_src), ntohs(icp->icmp_seq), ip->ip_ttl);
		if (timed)
			printf(" time=%.3f ms", rtt);
		printf("\n");
	}
	return (1);
}

static int	on_error(t_ping *p, struct ip *ip, struct icmp *icp, int len)
{
	struct ip	*oip;
	struct icmp	*oicp;
	int			ohl;

	if (len < 8 + (int)sizeof(struct ip) + 8)
		return (0);
	oip = &icp->icmp_ip;
	ohl = oip->ip_hl * 4;
	if (len < 8 + ohl + 8)
		return (0);
	oicp = (struct icmp *)((unsigned char *)oip + ohl);
	if (oip->ip_p != IPPROTO_ICMP || oicp->icmp_type != ICMP_ECHO
		|| ntohs(oicp->icmp_id) != p->id)
		return (0);
	if (p->quiet)
		return (0);
	printf("%d bytes from %s: %s\n", len, inet_ntoa(ip->ip_src),
		icmp_err_str(icp->icmp_type, icp->icmp_code));
	if (p->verbose)
		dump_original(oip, oicp);
	return (0);
}

int	recv_reply(t_ping *p)
{
	static unsigned char	buf[65536];
	struct ip				*ip;
	struct icmp				*icp;
	ssize_t					n;
	int						hlen;

	n = recv(p->sock, buf, sizeof(buf), MSG_DONTWAIT);
	if (n < (ssize_t)sizeof(struct ip))
		return (0);
	ip = (struct ip *)buf;
	hlen = ip->ip_hl * 4;
	if (hlen < 20 || n < hlen + ICMP_MINLEN)
		return (0);
	icp = (struct icmp *)(buf + hlen);
	if (icp->icmp_type == ICMP_ECHOREPLY)
		return (on_echo_reply(p, ip, icp, n - hlen));
	if (icp->icmp_type == ICMP_ECHO)
		return (0);
	return (on_error(p, ip, icp, n - hlen));
}
