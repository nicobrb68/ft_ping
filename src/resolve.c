#include "ft_ping.h"


void	resolve_host(t_ping *ping)
{
	struct addrinfo hints;
	struct addrinfo *res;
	struct sockaddr_in *address;

	memset(&hints, 0, sizeof(hints));
	hints.ai_family = AF_INET; // IPV4 only
	if (getaddrinfo(ping->host, NULL, &hints, &res) != 0)
	{
		fprintf(stderr, "ft_ping: unknown host\n");
		exit(1);
	}
	address = ((struct sockaddr_in *)res->ai_addr);
	ping->addr = *address;
	freeaddrinfo(res);
	if (inet_ntop(AF_INET, &ping->addr.sin_addr, ping->ip, sizeof(ping->ip) ) == NULL)
	{
		fprintf(stderr, "ft_ping: unknown host\n");
		exit(1);
	}
}