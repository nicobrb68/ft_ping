#include "ft_ping.h"

/*
** Internet checksum (RFC 1071): add the data as 16-bit words,
** fold the overflow back into 16 bits, then invert all the bits.
*/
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
		sum = (sum & 0xFFFF) + (sum >> 16);	// fold the overflow
	return (~sum);
}

/* Echo request: 8-byte ICMP header + size bytes of data (send time first) */
void	build_packet(t_ping *ping, char *packet)
{
	struct icmphdr	*icmp;
	struct timeval	now;

	memset(packet, 0, 8 + ping->size);
	icmp = (struct icmphdr *)packet;
	icmp->type = ICMP_ECHO;
	icmp->code = 0;
	icmp->un.echo.id = htons(ping->id);
	icmp->un.echo.sequence = htons(ping->seq);
	gettimeofday(&now, NULL);
	if (ping->size >= (int)sizeof(now))	// -s below 16: no room, no time
		memcpy(packet + 8, &now, sizeof(now));	// the reply echoes it back: used for the RTT
	icmp->checksum = checksum(packet, 8 + ping->size);	// last: it covers every byte
}
