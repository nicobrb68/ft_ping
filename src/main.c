#include "ft_ping.h"

int	main(int argc, char **argv)
{
	t_ping	ping;

	memset(&ping, 0, sizeof(ping));
	parse_args(argc, argv, &ping);
	resolve_host(&ping);
	printf("host = %s (%s)\n", ping.host, ping.ip);

	return (0);
}
