#include "ft_ping.h"

/* Build a new echo request and send it to the host */
void	send_packet(t_ping *ping)
{
	ssize_t	res;
	char	packet[MAX_PACKET];

	build_packet(ping, packet);
	res = sendto(ping->sockfd, packet, 8 + ping->size, 0,
			(struct sockaddr *)&ping->addr, sizeof(ping->addr));
	if (res == -1)	// inetutils stops right away, without the statistics
	{
		fflush(stdout);		// the lines already printed must come before the error
		fprintf(stderr, "ft_ping: sending packet: %s\n", strerror(errno));
		exit(1);
	}
	ping->transmitted++;
	ping->seen[ping->seq % SEEN_SIZE] = 0;	// no reply yet for this sequence
}
