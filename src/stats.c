#include "ft_ping.h"

/*
** Square root, the way inetutils computes it (Newton's method):
** it stops at a precision of prec, and returns 0 below prec
*/
static double	approx_sqrt(double a, double prec)
{
	double	x0;
	double	x1;
	double	diff;

	if (a < prec)
		return (0);
	x1 = a / 2;
	do
	{
		x0 = x1;
		x1 = (x0 + a / x0) / 2;		// each step gets closer to the root
		diff = x1 - x0;
		if (diff < 0)
			diff = -diff;
	}
	while (diff > prec);
	return (x1);
}

/* Summary printed when ping stops */
void	print_stats(t_ping *ping)
{
	int		loss;		// lost packets, in %
	int		total;		// every reply, duplicates included
	double	avg;
	double	variance;

	loss = 0;
	if (ping->transmitted > 0)
		loss = (ping->transmitted - ping->received) * 100 / ping->transmitted;
	printf("--- %s ping statistics ---\n", ping->host);
	printf("%d packets transmitted, %d packets received, ",
		ping->transmitted, ping->received);
	if (ping->duplicates > 0)
		printf("+%d duplicates, ", ping->duplicates);
	printf("%d%% packet loss\n", loss);

	/* no reply: no times to summarize */
	if (ping->received > 0)
	{
		total = ping->received + ping->duplicates;
		avg = ping->sum / total;
		variance = ping->sumsq / total - avg * avg;
		printf("round-trip min/avg/max/stddev = %.3f/%.3f/%.3f/%.3f ms\n",
			ping->min, avg, ping->max, approx_sqrt(variance, 0.0005));
	}
}
