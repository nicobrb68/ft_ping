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

/* Turn the --ttl text into a number between 1 and 255 */
static int	parse_ttl(char *value)
{
	char	*end;
	long	n;

	n = strtol(value, &end, 10);
	if (*value == '\0' || *end != '\0')
	{
		fprintf(stderr, "ft_ping: invalid value (`%s' near `%s')\n", value, end);
		exit(1);
	}
	if (n < 1)
	{
		fprintf(stderr, "ft_ping: option value too small: %s\n", value);
		exit(1);
	}
	if (n > 255)
	{
		fprintf(stderr, "ft_ping: option value too big: %s\n", value);
		exit(1);
	}
	return (n);
}

/* Read the command line: options (-v, -?, --ttl) and the host */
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
			if (name != NULL && strcmp(name, "ttl") == 0)
			{
				if (value != NULL)
					ping->ttl = parse_ttl(value + 1);
				else if (i + 1 < argc)
					ping->ttl = parse_ttl(argv[++i]);	// --ttl 64: next argument
				else
				{
					fprintf(stderr, "ft_ping: option '--ttl' requires an argument\n");
					usage_error();
				}
			}
			else if (name != NULL && value != NULL
				&& (strcmp(name, "verbose") == 0 || strcmp(name, "help") == 0))
			{
				fprintf(stderr, "ft_ping: option '--%s' doesn't allow an argument\n", name);
				usage_error();
			}
			else if (name != NULL && strcmp(name, "verbose") == 0)
				ping->verbose = 1;
			else if (name != NULL && strcmp(name, "help") == 0)
				print_help();
			else	// unknown, or an option of the system ping we don't handle
			{
				fprintf(stderr, "ft_ping: unrecognized option '%s'\n", arg);
				usage_error();
			}
		}

		/* short options: "-v", "-?", or grouped "-v?" -> one letter at a time */
		else if (!options_done && arg[0] == '-' && arg[1] != '\0')
		{
			for (int j = 1; arg[j] != '\0'; j++)
			{
				if (arg[j] == 'v')
					ping->verbose = 1;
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
