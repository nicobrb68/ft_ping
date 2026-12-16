#ifndef FT_PING_H
# define FT_PING_H

# include <stdio.h>
# include <stdlib.h>
# include <string.h>
# include <netdb.h>			// getaddrinfo, freeaddrinfo, struct addrinfo
# include <arpa/inet.h>		// inet_ntop
# include <netinet/in.h>	// struct sockaddr_in
# include <unistd.h>		// close
# include <errno.h>			// errno
# include <sys/time.h>		// gettimeofday, struct timeval
# include <netinet/ip_icmp.h>	// struct icmphdr, ICMP_ECHO
# include <netinet/ip.h>	// struct iphdr
# include <signal.h>
# include <math.h>			// sqrt
# include <limits.h>		// INT_MAX

# define EXIT_USAGE 64
# define MAX_DATA 65399			// biggest -s value accepted by the system ping
# define MAX_PACKET (8 + MAX_DATA)	// ICMP header + data
# define SEEN_SIZE 1024	// how many sequence numbers we remember, like inetutils

/*
** Reminder: struct icmphdr (from <netinet/ip_icmp.h>), 8 bytes
**
**	uint8_t		type;			message type
**	uint8_t		code;			type sub-code
**	uint16_t	checksum;
**	union {
**		struct { uint16_t id; uint16_t sequence; }	echo;	echo datagram
**		uint32_t									gateway;
**		struct { uint16_t reserved; uint16_t mtu; }	frag;
**	} un;
**
** ICMP types used by ping (already defined in <netinet/ip_icmp.h>):
**	ICMP_ECHOREPLY		0	the reply we wait for
**	ICMP_DEST_UNREACH	3	error, shown with -v
**	ICMP_ECHO			8	the request we send
**	ICMP_TIME_EXCEEDED	11	TTL error, shown with -v
*/

typedef struct s_ping
{
	int					verbose;
	char				*host;
	struct sockaddr_in	addr;					// the address in binary form, used to send packets
	char				ip[INET_ADDRSTRLEN];	// the same address as text, "142.250.201.14", for display
	int					sockfd;
	int					id;
	int					seq;
	int					raw;					// 1 if SOCK_RAW, 0 if SOCK_DGRAM
	int					ttl;					// --ttl value, 0 = system default
	int					tos;					// -T value, -1 = system default
	int					dontroute;				// -r: 1 = send only on the local network
	int					timeout;				// -w value in seconds, 0 = no limit
	int					size;					// -s: data bytes after the ICMP header (56)
	int					transmitted;			// echo requests sent
	int					received;				// echo replies
	int					duplicates;				// replies received twice
	char				seen[SEEN_SIZE];		// seen[seq % SEEN_SIZE] = 1 once replied
	double				min;					// fastest reply (ms)
	double				max;					// slowest reply (ms)
	double				sum;					// sum of the times, for the average
	double				sumsq;					// sum of the squared times, for the stddev
}	t_ping;

void	parse_args(int argc, char **argv, t_ping *ping);
void	resolve_host(t_ping *ping);
void	create_socket(t_ping *ping);
void	build_packet(t_ping *ping, char *packet);
void	send_packet(t_ping *ping);
void	recv_packet(t_ping *ping);
void	print_stats(t_ping *ping);

#endif
