#include "ft_ping.h"

void	stats_add(t_stats *s, double rtt)
{
	if (s->received == 0 || rtt < s->min)
		s->min = rtt;
	if (rtt > s->max)
		s->max = rtt;
	s->sum += rtt;
	s->sum_sq += rtt * rtt;
	s->received++;
}

void	print_stats(t_ping *p)
{
	t_stats	*s;
	double	avg;

	s = &p->stats;
	printf("--- %s ping statistics ---\n", p->canon);
	printf("%ld packets transmitted, %ld packets received, ",
		s->sent, s->received);
	if (s->sent)
		printf("%d%% packet loss\n",
			(int)(((s->sent - s->received) * 100) / s->sent));
	else
		printf("0%% packet loss\n");
	if (s->received && p->size >= (int)sizeof(struct timeval))
	{
		avg = s->sum / s->received;
		printf("round-trip min/avg/max/stddev = %.3f/%.3f/%.3f/%.3f ms\n",
			s->min, avg, s->max, sqrt(fabs(s->sum_sq / s->received - avg * avg)));
	}
}
