#include "ft_ping.h"

/* Open the ICMP socket: raw if we are root, else the unprivileged one */
void	create_socket(t_ping *ping)
{
	int				res;
	struct timeval	timeout;

	ping->raw = 1;
	res = socket(AF_INET, SOCK_RAW, IPPROTO_ICMP);	// needs root
	if (res == -1)
	{
		ping->raw = 0;
		res = socket(AF_INET, SOCK_DGRAM, IPPROTO_ICMP);	// fallback for testing without root
	}
	if (res == -1)
	{
		fprintf(stderr, "ft_ping: socket: %s\n", strerror(errno));
		exit(1);
	}
	/* recvfrom waits 1 second at most: a lost reply or Ctrl+C can't block it */
	timeout.tv_sec = 1;
	timeout.tv_usec = 0;
	setsockopt(res, SOL_SOCKET, SO_RCVTIMEO, &timeout, sizeof(timeout));
	ping->sockfd = res;
}
