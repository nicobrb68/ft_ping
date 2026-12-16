#include "ft_ping.h"

static volatile sig_atomic_t	g_stop = 0;	// set to 1 by Ctrl+C

/* Ctrl+C: only raise the flag, the main loop does the rest */
static void	handle_sigint(int sig)
{
	(void)sig;
	g_stop = 1;
}

/*
** Listen for replies until 1 second has passed since the request was sent,
** so a request leaves every second, whether the host answers or not.
** recvfrom never waits longer than the time left in that second.
*/
static void	wait_replies(t_ping *ping)
{
	struct timeval	start;
	struct timeval	now;
	struct timeval	left;
	long			waited;	// microseconds since start

	gettimeofday(&start, NULL);
	while (!g_stop)
	{
		gettimeofday(&now, NULL);
		waited = (now.tv_sec - start.tv_sec) * 1000000
			+ (now.tv_usec - start.tv_usec);
		if (waited >= 1000000)
			return ;
		left.tv_sec = (1000000 - waited) / 1000000;		// tv_usec must stay
		left.tv_usec = (1000000 - waited) % 1000000;	// below 1000000
		setsockopt(ping->sockfd, SOL_SOCKET, SO_RCVTIMEO, &left, sizeof(left));
		recv_packet(ping);
	}
}

int	main(int argc, char **argv)
{
	t_ping			ping;
	struct timeval	start;	// for -w
	struct timeval	now;

	memset(&ping, 0, sizeof(ping));
	ping.tos = -1;					// -T not given
	ping.size = 56;					// default data size: 64-byte packets
	ping.id = getpid() & 0xFFFF;	// identifies our packets (16 bits)
	parse_args(argc, argv, &ping);
	resolve_host(&ping);
	create_socket(&ping);
	printf("PING %s (%s): %d data bytes", ping.host, ping.ip, ping.size);
	if (ping.verbose)
		printf(", id 0x%04x = %d", ping.id, ping.id);	// our identifier, hex and decimal
	printf("\n");
	signal(SIGINT, handle_sigint);
	gettimeofday(&start, NULL);
	while (!g_stop)
	{
		send_packet(&ping);
		/* -w: stop right after the request sent at the time limit */
		gettimeofday(&now, NULL);
		if (ping.timeout > 0 && now.tv_sec - start.tv_sec
			+ (now.tv_usec - start.tv_usec) / 1000000.0 >= ping.timeout)
			break ;
		wait_replies(&ping);
		ping.seq++;
	}
	print_stats(&ping);
	close(ping.sockfd);
	if (ping.received == 0)
		return (1);	// no reply at all: failure, like inetutils
	return (0);
}
