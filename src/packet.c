#include "ft_ping.h"

static unsigned short	checksum(void *data, int len)
{
	unsigned short	*ptr;	// reads 2 bytes at a time
	unsigned int	sum;

	sum = 0;
	ptr = data;
	while (len > 1)
	{
		sum += *ptr;
		ptr++;
		len -= 2;
	}
	if (len == 1)
		sum += *(unsigned char *)ptr;	// odd size: last byte alone
	while (sum >> 16)
		sum = (sum & 0xFFFF) + (sum >> 16);
	return (~sum);
}

void	build_packet(t_ping *ping, char *packet)
{
	struct icmphdr	*icmp;
	struct timeval	now;

	memset(packet, 0, PACKET_SIZE);
	icmp = (struct icmphdr *)packet;
	icmp->type = ICMP_ECHO;
	icmp->code = 0;
	icmp->un.echo.id = htons(ping->id);
	icmp->un.echo.sequence = htons(ping->seq);
	gettimeofday(&now, NULL);
	memcpy(packet + 8, &now, sizeof(now));
	icmp->checksum = checksum(packet, PACKET_SIZE);
}
