#include "ft_ping.h"

/*
** Is this ICMP error about one of our echo requests?
** The error carries a copy of our IP header + the first 8 bytes of our ICMP:
** [ error ICMP (8) ][ copy of our IP header ][ copy of our ICMP (8) ]
*/
static int	is_our_error(t_ping *ping, struct icmphdr *icmp, int len)
{
	struct iphdr	*inner_ip;
	struct icmphdr	*inner_icmp;

	if (len < 8 + 20 + 8)	// too short to hold the copy
		return (0);
	inner_ip = (struct iphdr *)((char *)icmp + 8);
	if (len < 8 + inner_ip->ihl * 4 + 8)	// the copied IP header may have options
		return (0);
	inner_icmp = (struct icmphdr *)((char *)inner_ip + inner_ip->ihl * 4);
	return (inner_icmp->type == ICMP_ECHO
		&& ntohs(inner_icmp->un.echo.id) == ping->id);
}

/* The texts of the ICMP errors, same as inetutils (ping_echo.c) */
static const struct s_error
{
	int			type;
	int			code;
	const char	*text;
}	g_errors[] = {
	{ICMP_DEST_UNREACH, ICMP_NET_UNREACH, "Destination Net Unreachable"},
	{ICMP_DEST_UNREACH, ICMP_HOST_UNREACH, "Destination Host Unreachable"},
	{ICMP_DEST_UNREACH, ICMP_PROT_UNREACH, "Destination Protocol Unreachable"},
	{ICMP_DEST_UNREACH, ICMP_PORT_UNREACH, "Destination Port Unreachable"},
	{ICMP_DEST_UNREACH, ICMP_FRAG_NEEDED, "Fragmentation needed and DF set"},
	{ICMP_DEST_UNREACH, ICMP_SR_FAILED, "Source Route Failed"},
	{ICMP_DEST_UNREACH, ICMP_NET_UNKNOWN, "Network Unknown"},
	{ICMP_DEST_UNREACH, ICMP_HOST_UNKNOWN, "Host Unknown"},
	{ICMP_DEST_UNREACH, ICMP_HOST_ISOLATED, "Host Isolated"},
	{ICMP_DEST_UNREACH, ICMP_NET_UNR_TOS, "Destination Network Unreachable At This TOS"},
	{ICMP_DEST_UNREACH, ICMP_HOST_UNR_TOS, "Destination Host Unreachable At This TOS"},
	{ICMP_DEST_UNREACH, ICMP_PKT_FILTERED, "Packet Filtered"},
	{ICMP_DEST_UNREACH, ICMP_PREC_VIOLATION, "Precedence Violation"},
	{ICMP_DEST_UNREACH, ICMP_PREC_CUTOFF, "Precedence Cutoff"},
	{ICMP_TIME_EXCEEDED, ICMP_EXC_TTL, "Time to live exceeded"},
	{ICMP_TIME_EXCEEDED, ICMP_EXC_FRAGTIME, "Frag reassembly time exceeded"},
};

/* Print the text of an ICMP error, from its type and code */
static void	print_error_text(int type, int code)
{
	int	count;

	count = sizeof(g_errors) / sizeof(g_errors[0]);	// number of lines in the table
	for (int i = 0; i < count; i++)
	{
		if (g_errors[i].type == type && g_errors[i].code == code)
		{
			printf("%s\n", g_errors[i].text);
			return ;
		}
	}
	if (type == ICMP_DEST_UNREACH)
		printf("Dest Unreachable, Unknown Code: %d\n", code);
	else
		printf("Time exceeded, Unknown Code: %d\n", code);
}

/*
** -v: show the copy of our packet that came back inside an ICMP error,
** in the same format as inetutils (raw bytes, then field by field)
*/
static void	print_dump(struct iphdr *ip)
{
	unsigned char	*bytes;
	struct icmphdr	*icmp;
	struct in_addr	addr;
	int				hlen;

	bytes = (unsigned char *)ip;
	printf("IP Hdr Dump:\n ");
	for (int i = 0; i < 20; i++)
		printf("%02x%s", bytes[i], (i % 2) ? " " : "");	// bytes two by two
	printf("\n");
	printf("Vr HL TOS  Len   ID Flg  off TTL Pro  cks      Src\tDst\tData\n");
	printf(" %1x  %1x  %02x %04x %04x", ip->version, ip->ihl, ip->tos,
		ntohs(ip->tot_len), ntohs(ip->id));
	printf("   %1x %04x", (ntohs(ip->frag_off) & 0xe000) >> 13,	// 3 flag bits
		ntohs(ip->frag_off) & 0x1fff);							// 13 offset bits
	printf("  %02x  %02x %04x", ip->ttl, ip->protocol, ntohs(ip->check));
	addr.s_addr = ip->saddr;
	printf(" %s ", inet_ntoa(addr));
	addr.s_addr = ip->daddr;
	printf(" %s ", inet_ntoa(addr));
	hlen = ip->ihl * 4;
	for (int i = 20; i < hlen; i++)		// IP options, if any
		printf("%02x", bytes[i]);
	printf("\n");
	icmp = (struct icmphdr *)(bytes + hlen);
	printf("ICMP: type %d, code %d, size %d, id 0x%04x, seq 0x%04x\n",
		icmp->type, icmp->code, ntohs(ip->tot_len) - hlen,
		ntohs(icmp->un.echo.id), ntohs(icmp->un.echo.sequence));
}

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
	int					seq;
	int					dup;		// 1 if this sequence already had a reply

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

	/* ICMP error about one of our packets (only received with SOCK_RAW) */
	if (icmp->type == ICMP_TIME_EXCEEDED || icmp->type == ICMP_DEST_UNREACH)
	{
		if (ping->raw && is_our_error(ping, icmp, res - hlen))
		{
			printf("%zd bytes from %s: ", res - hlen, inet_ntoa(from.sin_addr));
			print_error_text(icmp->type, icmp->code);
			if (ping->verbose)
				print_dump((struct iphdr *)((char *)icmp + 8));	// our copied packet
		}
		return ;
	}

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
	/* a second reply to the same sequence is a duplicate */
	seq = ntohs(icmp->un.echo.sequence);
	dup = ping->seen[seq % SEEN_SIZE];
	ping->seen[seq % SEEN_SIZE] = 1;
	printf("%zd bytes from %s: icmp_seq=%d ttl=%d time=%.3f ms%s\n",
		res - hlen, inet_ntoa(from.sin_addr), seq, ttl, rtt,
		dup ? " (DUP!)" : "");
	/* update the statistics (duplicates count for the times too) */
	if (ping->received + ping->duplicates == 0 || rtt < ping->min)
		ping->min = rtt;
	if (rtt > ping->max)
		ping->max = rtt;
	ping->sum += rtt;
	ping->sumsq += rtt * rtt;
	if (dup)
		ping->duplicates++;
	else
		ping->received++;
}
