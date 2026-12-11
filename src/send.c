#include "ft_ping.h"

/* Build a new echo request and send it to the host */
void	send_packet(t_ping *ping)
{
	ssize_t	res;
	char	packet[PACKET_SIZE];

	build_packet(ping, packet);
	res = sendto(ping->sockfd, packet, PACKET_SIZE, 0, (struct sockaddr *)&ping->addr, sizeof(ping->addr));
	printf("[debug] sendto returned %zd\n", res);	// TEMPORARY: remove later
	if (res == -1)
		fprintf(stderr, "ft_ping: sending packet: %s\n", strerror(errno));
}
