#include "ft_traceroute.h"

static void	print_help(void)
{
	printf("Usage:\n"
		"  ft_traceroute [ -nR ] [ -f first_ttl ] [ -m max_ttl ] [ -p port ]"
		" [ -q nqueries ] [ -w waittime ] host\n"
		"Options:\n"
		"  -f first_ttl  --first=first_ttl\n"
		"                              Start from the first_ttl hop (instead"
		" from 1)\n"
		"  -m max_ttl  --max-hops=max_ttl\n"
		"                              Set the max number of hops (max TTL to"
		" be\n"
		"                              reached). Default is 30\n"
		"  -n                          Do not resolve IP addresses to their"
		" domain names\n"
		"  -R  --resolve               Resolve hop addresses to their domain"
		" names\n"
		"                              (reverse DNS with gethostbyaddr)\n"
		"  -p port  --port=port        Set the destination port to use. It is"
		" the\n"
		"                              initial udp port value, incremented by"
		" each\n"
		"                              probe (default is 33434)\n"
		"  -q nqueries  --queries=nqueries\n"
		"                              Set the number of probes per each hop."
		" Default is\n"
		"                              3 (max 10)\n"
		"  -w waittime  --wait=waittime\n"
		"                              Wait for a probe no more than waittime"
		" seconds\n"
		"                              (default 5.0)\n"
		"  --help                      Read this help and exit\n"
		"\n"
		"Arguments:\n"
		"+     host          The host to traceroute to\n");
}

/* strict number parse ("12", "0.5"): whole string, inside [min, max] */
static int	get_num(const char *s, double min, double max, double *out)
{
	double	div;

	if (!s || *s < '0' || *s > '9')
		return (-1);
	*out = 0;
	while (*s >= '0' && *s <= '9' && *out <= max)
		*out = *out * 10 + (*s++ - '0');
	div = 1;
	if (*s == '.')
		while (*++s >= '0' && *s <= '9')
			*out += (*s - '0') / (div *= 10);
	if (*s || *out < min || *out > max)
		return (-1);
	return (0);
}

static int	set_opt(t_tr *t, char opt, const char *val)
{
	double	n;

	if (opt == 'f' && !get_num(val, 1, 255, &n) && n == (int)n)
		return (t->first_ttl = n, 0);
	if (opt == 'm' && !get_num(val, 1, 255, &n) && n == (int)n)
		return (t->max_ttl = n, 0);
	if (opt == 'p' && !get_num(val, 1, 65535, &n) && n == (int)n)
		return (t->port = n, 0);
	if (opt == 'q' && !get_num(val, 1, TR_MAX_QUERIES, &n) && n == (int)n)
		return (t->nqueries = n, 0);
	if (opt == 'w' && !get_num(val, 0, 86400, &n))
		return (t->wait = n, 0);
	return (-1);
}

static const char	*long_opt(const char *a)
{
	static const char	*names[] = {"--first=", "--max-hops=", "--port=",
		"--queries=", "--wait=", NULL};
	int					i;

	i = 0;
	while (names[i] && strncmp(a, names[i], strlen(names[i])))
		i++;
	return (names[i]);
}

/* handles one "-x" / "-xVAL" / "--name=VAL" arg; returns args consumed */
static int	parse_opt(t_tr *t, char **argv, int i)
{
	const char	*name;
	const char	*val;
	char		opt;

	name = long_opt(argv[i]);
	if (name)
		opt = name[2];
	else if (argv[i][1] == 'n' && !argv[i][2])
		return (t->numeric = 1, 1);
	else if (!strcmp(argv[i], "--resolve")
		|| (argv[i][1] == 'R' && !argv[i][2]))
		return (t->resolve = 1, 1);
	else if (argv[i][1] && strchr("fmpqw", argv[i][1]) && argv[i][1] != '-')
		opt = argv[i][1];
	else
		return (fprintf(stderr, "Bad option `%s' (argc %d)\n", argv[i], i), -1);
	if (name)
		val = argv[i] + strlen(name);
	else
		val = argv[i][2] ? argv[i] + 2 : argv[i + 1];
	if (set_opt(t, opt, val) < 0)
		return (fprintf(stderr, "Cannot handle `-%c' option with arg `%s'"
				" (argc %d)\n", opt, val ? val : "", i), -1);
	return (name || argv[i][2] ? 1 : 2);
}

/* returns -1 to continue, otherwise the exit code */
int	parse_args(int argc, char **argv, t_tr *t)
{
	int	i;
	int	n;

	i = 1;
	while (i < argc)
	{
		if (!strcmp(argv[i], "--help"))
			return (print_help(), 0);
		if (argv[i][0] == '-' && argv[i][1])
		{
			n = parse_opt(t, argv, i);
			if (n < 0)
				return (2);
			i += n;
		}
		else if (t->host)
			return (fprintf(stderr, "Extra arg `%s' (position 2, argc %d)\n",
					argv[i], i), 2);
		else
			t->host = argv[i++];
	}
	if (!t->host)
		return (print_help(), 2);
	if (t->first_ttl > t->max_ttl)
		return (fprintf(stderr, "first hop out of range\n"), 2);
	return (-1);
}
