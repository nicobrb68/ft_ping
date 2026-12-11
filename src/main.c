#include "ft_ping.h"

int	main(int argc, char **argv)
{
	t_ping	ping;

	memset(&ping, 0, sizeof(ping));
	ping.id = getpid() & 0xFFFF;	// identifies our packets (16 bits)
	parse_args(argc, argv, &ping);
	resolve_host(&ping);
	create_socket(&ping);
	printf("PING %s (%s): 56 data bytes\n", ping.host, ping.ip);
	send_packet(&ping);
	recv_packet(&ping);
	close(ping.sockfd);
	return (0);
}
