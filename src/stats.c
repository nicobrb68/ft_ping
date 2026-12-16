#include "ft_ping.h"

/* Summary printed when ping stops */
void	print_stats(t_ping *ping)
{
	int		loss;		// lost packets, in %
	int		total;		// every reply, duplicates included
	double	avg;
	double	variance;
	double	stddev;

	loss = 0;
	if (ping->transmitted > 0)
		loss = (ping->transmitted - ping->received) * 100 / ping->transmitted;
	printf("--- %s ping statistics ---\n", ping->host);
	printf("%d packets transmitted, %d packets received, ",
		ping->transmitted, ping->received);
	if (ping->duplicates > 0)
		printf("+%d duplicates, ", ping->duplicates);
	printf("%d%% packet loss\n", loss);

	/* no reply, or -s below 16 (no time in the packets): no times to summarize */
	if (ping->received > 0 && ping->size >= (int)sizeof(struct timeval))
	{
		total = ping->received + ping->duplicates;
		avg = ping->sum / total;
		variance = ping->sumsq / total - avg * avg;
		stddev = 0;		// a tiny variance is shown as 0, like the system ping
		if (variance >= 0.0005)
			stddev = sqrt(variance);
		printf("round-trip min/avg/max/stddev = %.3f/%.3f/%.3f/%.3f ms\n",
			ping->min, avg, ping->max, stddev);
	}
}
