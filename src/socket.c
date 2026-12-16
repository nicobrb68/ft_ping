#include "ft_ping.h"

/* Open the ICMP socket: raw if we are root, else the unprivileged one */
void	create_socket(t_ping *ping)
{
	int	res;
	int	on;

	ping->raw = 1;
	res = socket(AF_INET, SOCK_RAW, IPPROTO_ICMP);	// needs root
	if (res == -1)
	{
		ping->raw = 0;
		res = socket(AF_INET, SOCK_DGRAM, IPPROTO_ICMP);	// fallback for testing without root
	}
	if (res == -1)
	{
		/* not root and the unprivileged socket is not allowed either */
		if (errno == EPERM || errno == EACCES || errno == EPROTONOSUPPORT)
			fprintf(stderr, "ft_ping: Lacking privilege for icmp socket.\n");
		else
			fprintf(stderr, "ft_ping: %s\n", strerror(errno));
		exit(1);
	}
	ping->sockfd = res;
	/* allow broadcast addresses (255.255.255.255), like inetutils */
	on = 1;
	if (setsockopt(res, SOL_SOCKET, SO_BROADCAST, &on, sizeof(on)) == -1)
	{
		fprintf(stderr, "ft_ping: setsockopt: %s\n", strerror(errno));
		exit(1);
	}
	/* -T: the type of service is in the IP header too */
	if (ping->tos >= 0
		&& setsockopt(res, IPPROTO_IP, IP_TOS, &ping->tos, sizeof(ping->tos)) == -1)
	{
		fprintf(stderr, "ft_ping: setsockopt: %s\n", strerror(errno));
		exit(1);
	}
	/* -r: no routing table, the host must be on our local network */
	if (ping->dontroute
		&& setsockopt(res, SOL_SOCKET, SO_DONTROUTE, &on, sizeof(on)) == -1)
	{
		fprintf(stderr, "ft_ping: setsockopt: %s\n", strerror(errno));
		exit(1);
	}
	/* the TTL is in the IP header: ask the kernel to put our value there */
	if (ping->ttl > 0
		&& setsockopt(res, IPPROTO_IP, IP_TTL, &ping->ttl, sizeof(ping->ttl)) == -1)
	{
		fprintf(stderr, "ft_ping: setsockopt: %s\n", strerror(errno));
		exit(1);
	}
}
