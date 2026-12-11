#include "ft_ping.h"

/* Wait for one packet and check that it is the reply to our ping */
void	recv_packet(t_ping *ping)
{
	ssize_t				res;
	char				buf[1024];	// room for the IP header, ICMP errors, etc.
	struct sockaddr_in	from;		// filled by recvfrom: who sent the packet
	socklen_t			fromlen;
	struct icmphdr		*icmp;
	struct iphdr		*ip;
	int					hlen;		// IP header length in bytes (0 with SOCK_DGRAM)

	fromlen = sizeof(from);
	res = recvfrom(ping->sockfd, buf, sizeof(buf), 0, (struct sockaddr *)&from, &fromlen);
	if (res == -1)
	{
		fprintf(stderr, "ft_ping: receiving packet: %s\n", strerror(errno));
		return ;
	}
	printf("[debug] received %zd bytes from %s\n", res, inet_ntoa(from.sin_addr));	// TEMPORARY: remove later

	/* SOCK_RAW gives the IP header first: skip it (its size is ihl * 4) */
	hlen = 0;
	if (ping->raw)
	{
		ip = (struct iphdr *)buf;
		hlen = ip->ihl * 4;
	}
	icmp = (struct icmphdr *)(buf + hlen);

	/* keep only echo replies to our own ping */
	/* (with SOCK_DGRAM the kernel sets the id itself and already filters) */
	if (icmp->type != ICMP_ECHOREPLY)
		return ;
	if (ping->raw && ntohs(icmp->un.echo.id) != ping->id)
		return ;
}
