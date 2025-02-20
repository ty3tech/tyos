/*
spectrum - quick an dirty spectrum analyzer
Written in 2012 by <Ahmet Inan> <xdsopl@googlemail.com>
To the extent possible under law, the author(s) have dedicated all copyright and related and neighboring rights to this software to the public domain worldwide. This software is distributed without any warranty.
You should have received a copy of the CC0 Public Domain Dedication along with this software. If not, see <http://creativecommons.org/publicdomain/zero/1.0/>.
*/


#include <math.h>
#include "t3/lib/spectrum/window.h"


#if OS_CAPS(CORE_STFT)

fft_real_t sinc(fft_real_t x)
{
	return 0 == x ? 1.0 : sinf(M_PI * x) / (M_PI * x);
}
fft_real_t rect(fft_real_t n, fft_real_t N, fft_real_t a)
{
	(void)a;
	return n >= 0.0 && n < N ? 1.0 : 0.0;
}
fft_real_t hann(fft_real_t n, fft_real_t N, fft_real_t a)
{
	(void)a;
	return 0.5 * (1.0 - cosf(2.0 * M_PI * n / (N - 1.0)));
}
fft_real_t hamming(fft_real_t n, fft_real_t N, fft_real_t a)
{
	(void)a;
	return 0.54 - 0.46 * cosf(2.0 * M_PI * n / (N - 1.0));
}
fft_real_t lanczos(fft_real_t n, fft_real_t N, fft_real_t a)
{
	(void)a;
	return sinc(2.0 * n / (N - 1.0) - 1.0);
}
fft_real_t gauss(fft_real_t n, fft_real_t N, fft_real_t o)
{
	return expf(- 1.0/2.0 * powf((n - (N - 1.0) / 2.0) / (o * (N - 1.0) / 2.0), 2.0));
}

fft_real_t i0f(fft_real_t x)
{
	// converges for -3*M_PI:3*M_PI in less than 20 iterations
	fft_real_t sum = 1.0, val = 1.0, c = 0.0;
	for (int n = 1; n < 20; n++) {
		fft_real_t tmp = x / (2 * n);
		val *= tmp * tmp;
		fft_real_t y = val - c;
		fft_real_t t = sum + y;
		c = (t - sum) - y;
		sum = t;
	}
	return sum;
}
fft_real_t kaiser(fft_real_t n, fft_real_t N, fft_real_t a)
{
	return i0f(M_PI * a * sqrtf(1.0 - powf((2.0 * n) / (N - 1.0) - 1.0, 2.0))) / i0f(M_PI * a);
}

#endif