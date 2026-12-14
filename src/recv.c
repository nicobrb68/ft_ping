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
	int					ttl;
	struct timeval		sent;
	struct timeval		now;
	double				rtt;

	fromlen = sizeof(from);
	res = recvfrom(ping->sockfd, buf, sizeof(buf), 0, (struct sockaddr *)&from, &fromlen);
	if (res == -1)
	{
		if (errno != EAGAIN && errno != EINTR)
			fprintf(stderr, "ft_ping: receiving packet: %s\n", strerror(errno));
		return ;
	}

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

	ttl = 0;	// unknown with SOCK_DGRAM (no IP header)
	if (ping->raw)
		ttl = ip->ttl;

	memcpy(&sent, (char *)icmp + 8, sizeof(sent));
	gettimeofday(&now, NULL);
	rtt = (now.tv_sec - sent.tv_sec) * 1000.0
		+ (now.tv_usec - sent.tv_usec) / 1000.0;
	printf("%zd bytes from %s: icmp_seq=%d ttl=%d time=%.3f ms\n",
		res - hlen, inet_ntoa(from.sin_addr),
		ntohs(icmp->un.echo.sequence), ttl, rtt);
	/* update the statistics (the first reply is always the min) */
	if (ping->received == 0 || rtt < ping->min)
		ping->min = rtt;
	if (rtt > ping->max)
		ping->max = rtt;
	ping->sum += rtt;
	ping->sumsq += rtt * rtt;
	ping->received++;
}
