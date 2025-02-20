/*
spectrum - quick an dirty spectrum analyzer
Written in 2012 by <Ahmet Inan> <xdsopl@googlemail.com>
To the extent possible under law, the author(s) have dedicated all copyright and related and neighboring rights to this software to the public domain worldwide. This software is distributed without any warranty.
You should have received a copy of the CC0 Public Domain Dedication along with this software. If not, see <http://creativecommons.org/publicdomain/zero/1.0/>.
*/


#ifndef WINDOW_H
#define WINDOW_H

#include "t3/shared/fft.h"

#if OS_CAPS(CORE_STFT)

fft_real_t sinc(fft_real_t);
fft_real_t rect(fft_real_t, fft_real_t, fft_real_t);
fft_real_t hann(fft_real_t, fft_real_t, fft_real_t);
fft_real_t hamming(fft_real_t, fft_real_t, fft_real_t);
fft_real_t lanczos(fft_real_t, fft_real_t, fft_real_t);
fft_real_t gauss(fft_real_t, fft_real_t, fft_real_t);
fft_real_t kaiser(fft_real_t, fft_real_t, fft_real_t);

#endif

#endif