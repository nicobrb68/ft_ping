#include "ft_ping.h"

int	main(int argc, char **argv)
{
	t_ping	ping;
	char	packet[PACKET_SIZE];

	memset(&ping, 0, sizeof(ping));
	ping.id = getpid() & 0xFFFF;
	parse_args(argc, argv, &ping);
	resolve_host(&ping);
	create_socket(&ping);
	build_packet(&ping, packet);
	for (int i = 0; i < 8; i++)
		printf("%02x ", (unsigned char)packet[i]);
	printf("\n");
	printf("sockfd = %d\n", ping.sockfd);
	close(ping.sockfd);
	printf("PING %s (%s): 56 data bytes\n", ping.host, ping.ip);
	return (0);
}
