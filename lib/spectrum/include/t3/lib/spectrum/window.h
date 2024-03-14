/*
spectrum - quick an dirty spectrum analyzer
Written in 2012 by <Ahmet Inan> <xdsopl@googlemail.com>
To the extent possible under law, the author(s) have dedicated all copyright and related and neighboring rights to this software to the public domain worldwide. This software is distributed without any warranty.
You should have received a copy of the CC0 Public Domain Dedication along with this software. If not, see <http://creativecommons.org/publicdomain/zero/1.0/>.
*/


#ifndef WINDOW_H
#define WINDOW_H
double sinc(double);
double rect(double, double, double);
double hann(double, double, double);
double hamming(double, double, double);
double lanczos(double, double, double);
double gauss(double, double, double);
double kaiser(double, double, double);

#endif

