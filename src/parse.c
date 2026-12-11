#include "ft_ping.h"

/* Placeholder: replace with the exact output of inetutils `ping -?` */
static char	*help =
	"Usage: ping [OPTION...] HOST ...\n"
	"Send ICMP ECHO_REQUEST packets to network hosts.\n"
	"\n"
	"  -v, --verbose              verbose output\n"
	"  -?, --help                 give this help list\n";

static void	print_help(void)
{
	printf("%s", help);
	exit(0);
}

static void	usage_error(void)
{
	fprintf(stderr, "Try 'ft_ping --help' or 'ft_ping --usage' for more information.\n");
	exit(EXIT_USAGE);
}

/* True if arg is "--" + the start of name: "--verb" matches "verbose" */
static int	is_long_option(char *arg, char *name)
{
	int	len;

	len = strlen(arg + 2);
	return (len > 0 && strncmp(arg + 2, name, len) == 0);
}

/* Read the command line: options (-v, -?) and the host */
void	parse_args(int argc, char **argv, t_ping *ping)
{
	int	options_done;

	options_done = 0;
	for (int i = 1; i < argc; i++)
	{
		char	*arg = argv[i];

		/* "--" alone: everything after it is a host */
		if (!options_done && strcmp(arg, "--") == 0)
			options_done = 1;

		/* long option: --verbose, --help */
		else if (!options_done && arg[0] == '-' && arg[1] == '-')
		{
			if (is_long_option(arg, "verbose"))
				ping->verbose = 1;
			else if (is_long_option(arg, "help"))
				print_help();
			else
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
