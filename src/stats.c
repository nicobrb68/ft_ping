#include "ft_ping.h"

/* Summary printed when ping stops */
void	print_stats(t_ping *ping)
{
	int		loss;		// lost packets, in %
	double	avg;
	double	variance;
	double	stddev;

	loss = 0;
	if (ping->transmitted > 0)
		loss = (ping->transmitted - ping->received) * 100 / ping->transmitted;
	printf("--- %s ping statistics ---\n", ping->host);
	printf("%d packets transmitted, %d packets received, %d%% packet loss\n",
		ping->transmitted, ping->received, loss);

	/* no reply: no times to summarize */
	if (ping->received > 0)
	{
		avg = ping->sum / ping->received;
		variance = ping->sumsq / ping->received - avg * avg;
		if (variance < 0)
			variance = 0;	// rounding error: the real value is 0
		stddev = sqrt(variance);
		printf("round-trip min/avg/max/stddev = %.3f/%.3f/%.3f/%.3f ms\n",
			ping->min, avg, ping->max, stddev);
	}
}
