#include "ft_ping.h"

#define TRY_HELP "Try 'ft_ping --help' or 'ft_ping --usage' for more information.\n"
#define OPT_TTL 256
#define OPT_HELP 257
#define OPT_USAGE 258

void	print_usage(void)
{
	printf("Usage: ft_ping [OPTION...] HOST ...\n"
		"Send ICMP ECHO_REQUEST packets to network hosts.\n\n"
		" Options valid for all request types:\n\n"
		"  -c, --count=NUMBER         stop after sending NUMBER packets\n"
		"  -i, --interval=NUMBER      wait NUMBER seconds between sending each packet\n"
		"  -n, --numeric              do not resolve host addresses\n"
		"  -r, --ignore-routing       send directly to a host on an attached network\n"
		"      --ttl=N                specify N as time-to-live\n"
		"  -T, --tos=NUM              set type of service (TOS) to NUM\n"
		"  -v, --verbose              verbose output\n"
		"  -w, --timeout=N            stop after N seconds\n"
		"  -W, --linger=N             number of seconds to wait for response\n\n"
		" Options valid for --echo requests:\n\n"
		"  -f, --flood                flood ping (root only)\n"
		"  -l, --preload=NUMBER       send NUMBER packets as fast as possible before\n"
		"                             falling into normal mode of behavior (root only)\n"
		"  -p, --pattern=PATTERN      fill ICMP packet with given pattern (hex)\n"
		"  -q, --quiet                quiet output\n"
		"  -s, --size=NUMBER          send NUMBER data octets\n\n"
		"  -?, --help                 give this help list\n"
		"      --usage                give a short usage message\n\n"
		"Mandatory or optional arguments to long options are also mandatory or "
		"optional\nfor any corresponding short options.\n\n"
		"Options marked with (root only) are available only to superuser.\n");
}

static void	print_short_usage(void)
{
	printf("Usage: ft_ping [-nrvfq?] [-c NUMBER] [-i NUMBER] [-T NUM] [-w N] "
		"[-W N]\n"
		"            [-l NUMBER] [-p PATTERN] [-s NUMBER] [--count=NUMBER]\n"
		"            [--interval=NUMBER] [--numeric] [--ignore-routing] "
		"[--ttl=N]\n"
		"            [--tos=NUM] [--verbose] [--timeout=N] [--linger=N] "
		"[--flood]\n"
		"            [--preload=NUMBER] [--pattern=PATTERN] [--quiet]\n"
		"            [--size=NUMBER] [--help] [--usage] HOST ...\n");
}

/*
** Strict number parse. Returns 0 if ok, else the exit status (inetutils:
** 1 for bad values, 64 for a non-number given to -i).
** Negative values are "too big": inetutils reads them as unsigned.
*/
static int	get_num(int c, const char *s, double min, double max, double *out)
{
	char	*end;

	errno = 0;
	*out = strtod(s, &end);
	if (end == s || *end != '\0' || errno)
	{
		fprintf(stderr, "ft_ping: invalid value (`%s' near `%s')\n", s, end);
		if (c == 'i')
			return (fprintf(stderr, TRY_HELP), 64);
		return (1);
	}
	if (*out < 0 && c != 'i' && c != 'c')
		*out = max + 1;
	if (*out < min)
		fprintf(stderr, "ft_ping: option value too small: %s\n", s);
	else if (*out > max)
		fprintf(stderr, "ft_ping: option value too big: %s\n", s);
	else
		return (0);
	return (1);
}

static int	get_preload(const char *s, long *out)
{
	char	*end;

	errno = 0;
	*out = strtol(s, &end, 10);
	if (end == s || *end != '\0' || errno || *out < 0 || *out > 2147483647)
	{
		fprintf(stderr, "ft_ping: invalid preload value (%s)\n", s);
		return (1);
	}
	return (0);
}

static int	hexval(char c)
{
	if (c >= '0' && c <= '9')
		return (c - '0');
	if (c >= 'a' && c <= 'f')
		return (c - 'a' + 10);
	if (c >= 'A' && c <= 'F')
		return (c - 'A' + 10);
	return (-1);
}

static int	parse_pattern(const char *s, t_ping *p)
{
	const char	*c;
	int			hi;
	int			lo;

	c = s;
	p->pattern_len = 0;
	while (*c && p->pattern_len < PING_PATTERN_MAX)
	{
		hi = hexval(c[0]);
		lo = c[1] ? hexval(c[1]) : 0;
		if (hi < 0 || lo < 0)
		{
			fprintf(stderr, "ft_ping: error in pattern near %s\n", c);
			return (1);
		}
		p->pattern[p->pattern_len++] = c[1] ? hi * 16 + lo : hi;
		c += c[1] ? 2 : 1;
	}
	return (0);
}

/* returns 0 if ok, else the exit status */
static int	set_opt(int c, t_ping *p)
{
	double	v;
	int		err;

	if (c == 'v')
		p->verbose = 1;
	else if (c == 'q')
		p->quiet = 1;
	else if (c == 'f')
		p->flood = 1;
	else if (c == 'r')
		p->dontroute = 1;
	else if (c == 'n')
		;	/* we never do reverse DNS anyway */
	else if (c == 'p')
		return (parse_pattern(optarg, p));
	else if (c == 'l')
		return (get_preload(optarg, &p->preload));
	else if (c == 'c')
	{
		/* negative = huge unsigned count in inetutils, i.e. never stops */
		if (get_num(c, optarg, -9e18, 9e18, &v))
			return (1);
		p->count = (v < 0) ? 0 : (long)v;
	}
	else
	{
		err = 0;
		if (c == 'i')
			err = get_num(c, optarg, 0, 2147483, &v);
		else if (c == 's')
			err = get_num(c, optarg, 0, PING_MAX_DATA, &v);
		else if (c == 'T')
			err = get_num(c, optarg, 0, 255, &v);
		else if (c == OPT_TTL)
			err = get_num(c, optarg, 1, 255, &v);
		else if (c == 'w' || c == 'W')
			err = get_num(c, optarg, 1, 2147483647, &v);
		if (err)
			return (err);
		else if (c == 'i')
		{
			p->interval = v;
			p->interval_set = 1;
		}
		else if (c == 's')
			p->size = (int)v;
		else if (c == 'T')
			p->tos = (int)v;
		else if (c == OPT_TTL)
			p->ttl = (int)v;
		else if (c == 'w')
			p->deadline = (long)v;
		else if (c == 'W')
			p->linger = (long)v;
	}
	return (0);
}

/* -1 = go on and ping, otherwise the exit status to quit with */
int	parse_args(int argc, char **argv, t_ping *p)
{
	static struct option	longs[] = {
	{"verbose", no_argument, 0, 'v'}, {"help", no_argument, 0, OPT_HELP},
	{"usage", no_argument, 0, OPT_USAGE},
	{"count", required_argument, 0, 'c'},
	{"interval", required_argument, 0, 'i'},
	{"flood", no_argument, 0, 'f'}, {"preload", required_argument, 0, 'l'},
	{"numeric", no_argument, 0, 'n'}, {"quiet", no_argument, 0, 'q'},
	{"ignore-routing", no_argument, 0, 'r'},
	{"size", required_argument, 0, 's'}, {"tos", required_argument, 0, 'T'},
	{"ttl", required_argument, 0, OPT_TTL},
	{"timeout", required_argument, 0, 'w'},
	{"linger", required_argument, 0, 'W'},
	{"pattern", required_argument, 0, 'p'}, {0, 0, 0, 0}};
	int						c;
	int						err;

	p->size = PING_DATA_LEN;
	p->interval = 1;
	p->linger = 10;
	opterr = 0;
	while ((c = getopt_long(argc, argv, "?vc:i:fl:nqrs:T:w:W:p:", longs, 0)) != -1)
	{
		/* '?' with optopt 0 is either -? or an unknown --long option */
		if (c == OPT_HELP || (c == '?' && !optopt
				&& strncmp(argv[optind - 1], "--", 2)))
			return (print_usage(), 0);
		if (c == OPT_USAGE)
			return (print_short_usage(), 0);
		if (c == '?')
		{
			if (optopt && !strncmp(argv[optind - 1], "--", 2))
				fprintf(stderr, "ft_ping: option '%s' requires an argument\n",
					argv[optind - 1]);
			else if (optopt && strchr("ciflsTwWp", optopt))
				fprintf(stderr, "ft_ping: option requires an argument -- '%c'\n", optopt);
			else if (optopt)
				fprintf(stderr, "ft_ping: invalid option -- '%c'\n", optopt);
			else
				fprintf(stderr, "ft_ping: unrecognized option '%s'\n", argv[optind - 1]);
			return (fprintf(stderr, TRY_HELP), 64);
		}
		err = set_opt(c, p);
		if (err)
			return (err);
	}
	if (optind >= argc)
	{
		fprintf(stderr, "ft_ping: missing host operand\n" TRY_HELP);
		return (64);
	}
	p->host = argv[optind];
	if (p->flood && !p->interval_set)
		p->interval = 0.01;
	return (-1);
}
