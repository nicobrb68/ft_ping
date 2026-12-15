#include "ft_ping.h"

/* Open the ICMP socket: raw if we are root, else the unprivileged one */
void	create_socket(t_ping *ping)
{
	int	res;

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
	ping->sockfd = res;
	/* the TTL is in the IP header: ask the kernel to put our value there */
	if (ping->ttl > 0
		&& setsockopt(res, IPPROTO_IP, IP_TTL, &ping->ttl, sizeof(ping->ttl)) == -1)
	{
		fprintf(stderr, "ft_ping: setsockopt: %s\n", strerror(errno));
		exit(1);
	}
}
