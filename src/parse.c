#include "ft_ping.h"

/* Print the help: same text as `ping -?`, with our program name */
static void	print_help(void)
{
	char	*help;

	help =
		"Usage: ft_ping [OPTION...] HOST ...\n"
		"Send ICMP ECHO_REQUEST packets to network hosts.\n"
		"\n"
		" Options controlling ICMP request types:\n"
		"      --address              send ICMP_ADDRESS packets (root only)\n"
		"      --echo                 send ICMP_ECHO packets (default)\n"
		"      --mask                 same as --address\n"
		"      --timestamp            send ICMP_TIMESTAMP packets\n"
		"  -t, --type=TYPE            send TYPE packets\n"
		"\n"
		" Options valid for all request types:\n"
		"\n"
		"  -c, --count=NUMBER         stop after sending NUMBER packets\n"
		"  -d, --debug                set the SO_DEBUG option\n"
		"  -i, --interval=NUMBER      wait NUMBER seconds between sending each packet\n"
		"  -n, --numeric              do not resolve host addresses\n"
		"  -r, --ignore-routing       send directly to a host on an attached network\n"
		"      --ttl=N                specify N as time-to-live\n"
		"  -T, --tos=NUM              set type of service (TOS) to NUM\n"
		"  -v, --verbose              verbose output\n"
		"  -w, --timeout=N            stop after N seconds\n"
		"  -W, --linger=N             number of seconds to wait for response\n"
		"\n"
		" Options valid for --echo requests:\n"
		"\n"
		"  -f, --flood                flood ping (root only)\n"
		"      --ip-timestamp=FLAG    IP timestamp of type FLAG, which is one of\n"
		"                             \"tsonly\" and \"tsaddr\"\n"
		"  -l, --preload=NUMBER       send NUMBER packets as fast as possible before\n"
		"                             falling into normal mode of behavior (root only)\n"
		"  -p, --pattern=PATTERN      fill ICMP packet with given pattern (hex)\n"
		"  -q, --quiet                quiet output\n"
		"  -R, --route                record route\n"
		"  -s, --size=NUMBER          send NUMBER data octets\n"
		"\n"
		"  -?, --help                 give this help list\n"
		"      --usage                give a short usage message\n"
		"  -V, --version              print program version\n"
		"\n"
		"Mandatory or optional arguments to long options are also mandatory or optional\n"
		"for any corresponding short options.\n"
		"\n"
		"Options marked with (root only) are available only to superuser.\n"
		"\n"
		"Report bugs to <bug-inetutils@gnu.org>.\n";
	printf("%s", help);
	exit(0);
}

static void	usage_error(void)
{
	fprintf(stderr, "Try 'ft_ping --help' or 'ft_ping --usage' for more information.\n");
	exit(EXIT_USAGE);
}

/*
** Find the long option typed: "--verb" or "--verb=x" -> "verbose".
** Like the system ping, the start of a name is enough if no other option
** starts the same way. The list holds every option of the system ping,
** even the ones we don't handle, in the order it shows them.
*/
static const char	*find_long_option(char *arg)
{
	const char	*names[] = {"address", "echo", "mask", "timestamp", "type",
		"count", "debug", "interval", "numeric", "ignore-routing", "tos",
		"ttl", "verbose", "timeout", "linger", "flood", "ip-timestamp",
		"preload", "pattern", "quiet", "route", "size", "help", "usage",
		"program-name", "version", NULL};
	int			len;	// length of the name typed, without "--" and "=..."
	int			count;	// how many names start like it
	int			found;

	len = 0;
	while (arg[2 + len] != '\0' && arg[2 + len] != '=')
		len++;
	count = 0;
	found = 0;
	for (int i = 0; names[i] != NULL; i++)
	{
		if (strncmp(arg + 2, names[i], len) == 0)
		{
			if ((int)strlen(names[i]) == len)
				return (names[i]);	// the full name: no doubt
			count++;
			found = i;
		}
	}
	if (count == 1)
		return (names[found]);
	if (count > 1)
	{
		fprintf(stderr, "ft_ping: option '%s' is ambiguous; possibilities:", arg);
		for (int i = 0; names[i] != NULL; i++)
			if (strncmp(arg + 2, names[i], len) == 0)
				fprintf(stderr, " '--%s'", names[i]);
		fprintf(stderr, "\n");
		usage_error();
	}
	return (NULL);	// no option starts like that
}

/*
** Turn an option value into a number between min and max.
** Like the system ping it is read as unsigned: "-5" wraps to a huge
** number, so it is "too big", while "-0" is 0, "too small".
*/
static int	parse_number(char *value, unsigned long min, unsigned long max)
{
	char			*end;
	unsigned long	n;

	errno = 0;
	n = strtoul(value, &end, 10);
	if (*value == '\0' || *end != '\0')
	{
		fprintf(stderr, "ft_ping: invalid value (`%s' near `%s')\n", value, end);
		exit(1);
	}
	if (n < min)
	{
		fprintf(stderr, "ft_ping: option value too small: %s\n", value);
		exit(1);
	}
	if (n > max || errno == ERANGE)
	{
		fprintf(stderr, "ft_ping: option value too big: %s\n", value);
		exit(1);
	}
	return (n);
}

/* Store the value of an option that takes one: --ttl, -T / --tos, -w / --timeout, -s / --size */
static void	set_value(t_ping *ping, const char *name, char *value)
{
	if (strcmp(name, "ttl") == 0)
		ping->ttl = parse_number(value, 1, 255);
	else if (strcmp(name, "tos") == 0)
		ping->tos = parse_number(value, 0, 255);
	else if (strcmp(name, "size") == 0)
		ping->size = parse_number(value, 0, MAX_DATA);
	else
		ping->timeout = parse_number(value, 1, INT_MAX);
}

/* True for the long options we handle that take a value */
static int	takes_value(const char *name)
{
	return (strcmp(name, "ttl") == 0 || strcmp(name, "tos") == 0
		|| strcmp(name, "timeout") == 0 || strcmp(name, "size") == 0);
}

/* True for the long options we handle that take no value */
static int	is_flag(const char *name)
{
	return (strcmp(name, "verbose") == 0 || strcmp(name, "help") == 0
		|| strcmp(name, "ignore-routing") == 0);
}

/* Read the command line: options (-v, -?, -r, -T, -w, -s, --ttl) and the host */
void	parse_args(int argc, char **argv, t_ping *ping)
{
	int			options_done;
	const char	*name;		// full name of a long option
	char		*value;		// what follows '=' in a long option, or NULL

	options_done = 0;
	for (int i = 1; i < argc; i++)
	{
		char	*arg = argv[i];

		/* "--" alone: everything after it is a host */
		if (!options_done && strcmp(arg, "--") == 0)
			options_done = 1;

		/* long option: --verbose, --help, --ttl=N or --ttl N */
		else if (!options_done && arg[0] == '-' && arg[1] == '-')
		{
			name = find_long_option(arg);
			value = strchr(arg, '=');	// "--ttl=64": the value is after the '='
			if (name != NULL && takes_value(name))
			{
				if (value != NULL)
					set_value(ping, name, value + 1);
				else if (i + 1 < argc)
					set_value(ping, name, argv[++i]);	// --ttl 64: next argument
				else
				{
					fprintf(stderr, "ft_ping: option '--%s' requires an argument\n", name);
					usage_error();
				}
			}
			else if (name != NULL && is_flag(name) && value != NULL)
			{
				fprintf(stderr, "ft_ping: option '--%s' doesn't allow an argument\n", name);
				usage_error();
			}
			else if (name != NULL && strcmp(name, "verbose") == 0)
				ping->verbose = 1;
			else if (name != NULL && strcmp(name, "ignore-routing") == 0)
				ping->dontroute = 1;
			else if (name != NULL && strcmp(name, "help") == 0)
				print_help();
			else	// unknown, or an option of the system ping we don't handle
			{
				fprintf(stderr, "ft_ping: unrecognized option '%s'\n", arg);
				usage_error();
			}
		}

		/* short options: "-v", "-?", or grouped "-vr" -> one letter at a time */
		/* -T, -w and -s take a value: the rest of the word ("-w5") or the next one */
		else if (!options_done && arg[0] == '-' && arg[1] != '\0')
		{
			for (int j = 1; arg[j] != '\0'; j++)
			{
				if (arg[j] == 'T' || arg[j] == 'w' || arg[j] == 's')
				{
					if (arg[j] == 'T')
						name = "tos";
					else if (arg[j] == 'w')
						name = "timeout";
					else
						name = "size";
					if (arg[j + 1] != '\0')
						set_value(ping, name, arg + j + 1);
					else if (i + 1 < argc)
						set_value(ping, name, argv[++i]);
					else
					{
						fprintf(stderr, "ft_ping: option requires an argument -- '%c'\n", arg[j]);
						usage_error();
					}
					break ;		// the rest of the word was the value
				}
				else if (arg[j] == 'v')
					ping->verbose = 1;
				else if (arg[j] == 'r')
					ping->dontroute = 1;
				else if (arg[j] == '?')
					print_help();
				else
				{
					fprintf(stderr, "ft_ping: invalid option -- '%c'\n", arg[j]);
					usage_error();
				}
			}
		}

		/* otherwise it is the host (a lone "-" too) */
		else if (ping->host == NULL)
			ping->host = arg;
	}
	if (ping->host == NULL)
	{
		fprintf(stderr, "ft_ping: missing host operand\n");
		usage_error();
	}
}
