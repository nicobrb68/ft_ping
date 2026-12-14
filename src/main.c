#include "ft_ping.h"

static volatile sig_atomic_t	g_stop = 0;	// set to 1 by Ctrl+C

/* Ctrl+C: only raise the flag, the main loop does the rest */
static void	handle_sigint(int sig)
{
	(void)sig;
	g_stop = 1;
}

int	main(int argc, char **argv)
{
	t_ping	ping;

	memset(&ping, 0, sizeof(ping));
	ping.id = getpid() & 0xFFFF;	// identifies our packets (16 bits)
	parse_args(argc, argv, &ping);
	resolve_host(&ping);
	create_socket(&ping);
	printf("PING %s (%s): 56 data bytes\n", ping.host, ping.ip);
	signal(SIGINT, handle_sigint);
	while (!g_stop)
	{
		send_packet(&ping);
		recv_packet(&ping);
		ping.seq++;
		sleep(1);
	}
	print_stats(&ping);
	close(ping.sockfd);
	return (0);
}
