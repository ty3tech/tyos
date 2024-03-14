/*
spectrum - quick an dirty spectrum analyzer
Written in 2012 by <Ahmet Inan> <xdsopl@googlemail.com>
To the extent possible under law, the author(s) have dedicated all copyright and related and neighboring rights to this software to the public domain worldwide. This software is distributed without any warranty.
You should have received a copy of the CC0 Public Domain Dedication along with this software. If not, see <http://creativecommons.org/publicdomain/zero/1.0/>.
*/


#include <math.h>
#include "t3/lib/spectrum/window.h"

double sinc(double x)
{
	return 0 == x ? 1.0 : sinf(M_PI * x) / (M_PI * x);
}
double rect(double n, double N, double a)
{
	(void)a;
	return n >= 0.0 && n < N ? 1.0 : 0.0;
}
double hann(double n, double N, double a)
{
	(void)a;
	return 0.5 * (1.0 - cosf(2.0 * M_PI * n / (N - 1.0)));
}
double hamming(double n, double N, double a)
{
	(void)a;
	return 0.54 - 0.46 * cosf(2.0 * M_PI * n / (N - 1.0));
}
double lanczos(double n, double N, double a)
{
	(void)a;
	return sinc(2.0 * n / (N - 1.0) - 1.0);
}
double gauss(double n, double N, double o)
{
	return expf(- 1.0/2.0 * powf((n - (N - 1.0) / 2.0) / (o * (N - 1.0) / 2.0), 2.0));
}

double i0f(double x)
{
	// converges for -3*M_PI:3*M_PI in less than 20 iterations
	double sum = 1.0, val = 1.0, c = 0.0;
	for (int n = 1; n < 20; n++) {
		double tmp = x / (2 * n);
		val *= tmp * tmp;
		double y = val - c;
		double t = sum + y;
		c = (t - sum) - y;
		sum = t;
	}
	return sum;
}
double kaiser(double n, double N, double a)
{
	return i0f(M_PI * a * sqrtf(1.0 - powf((2.0 * n) / (N - 1.0) - 1.0, 2.0))) / i0f(M_PI * a);
}

