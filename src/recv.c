#include "ft_ping.h"

void	recv_packet(t_ping *ping)
{
	ssize_t				res;
	char				buf[1024];
	struct sockaddr_in	from;
	socklen_t			fromlen;

	fromlen = sizeof(from);
	res = recvfrom(ping->sockfd, buf, sizeof(buf), 0, (struct sockaddr *)&from, &fromlen);
	if (res == -1)
		fprintf(stderr, "ft_ping: receiving packet: %s\n", strerror(errno));
	printf("[debug] received %zd bytes from %s\n", res, inet_ntoa(from.sin_addr));	// TEMPORARY: remove later
}
