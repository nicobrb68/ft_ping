#ifndef FT_PING_H
# define FT_PING_H

# include <stdio.h>
# include <stdlib.h>
# include <string.h>
# include <netdb.h>        // getaddrinfo, freeaddrinfo, struct addrinfo
# include <arpa/inet.h>    // inet_ntop
# include <netinet/in.h>   // struct sockaddr_in

# define EXIT_USAGE 64

typedef struct s_ping
{
	int		verbose;
	char	*host;
	struct sockaddr_in  addr;      // the address in binary form, used to send packets
	char                ip[INET_ADDRSTRLEN];    // the same address as text, "142.250.201.14", for display
}	t_ping;

void	parse_args(int argc, char **argv, t_ping *ping);
void	resolve_host(t_ping *ping);

#endif
