/* Factored discrete Fourier transform, or FFT, and its inverse iFFT */
#include "t3/shared/fft.h"
#include "t3/props.h"


#if OS_CAPS(CORE_FFT)

#if OS_CAPS(CORE_PROPS)
static float __fft_dc_offset = FFT_DC_OFFSET;
static uint32_t __fft_sample_size = FFT_SAMPLE_SIZE;
prop_t fft_dc_offset_prop;
prop_t fft_sample_size_prop;
#endif

static void __fft_init() {
#if OS_CAPS(CORE_PROPS)
    prop_config_t prop_config = PROP_CONFIG_DEFAULT();
    prop_config.name = "fft_dc_offset";
    prop_config.description = "DC offset for FFT";
    prop_config.datatype = DATATYPE_FLOAT32;
    prop_config.pvalue = &__fft_dc_offset;

    prop_init(&fft_dc_offset_prop, &prop_config);
    prop_set_float(&fft_dc_offset_prop, FFT_DC_OFFSET);

    prop_config.name = "fft_sample_size";
    prop_config.description = "sample size for FFT";
    prop_config.datatype = DATATYPE_UINT32;
    prop_config.pvalue = &__fft_sample_size;
    prop_init(&fft_sample_size_prop, &prop_config);
    prop_set_uint32(&fft_sample_size_prop, FFT_SAMPLE_SIZE);
#endif
}

STARTUP_TASK(__fft_init, TASK_PRIORITY_MIN, NULL);

#endif


// #define q	3		/* for 2^3 points */
// #define N	(1<<q)		/* N-point FFT, iFFT */



/* Print a vector of complexes as ordered pairs. */
// static void print_vector(const char *title, complex_t *x, int n) {
//     int i;
//     printf("%s (dim=%d):", title, n);
//     for(i=0; i<n; i++ ) {
//         printf(" %5.2f,%5.2f ", x[i].re,x[i].im);
//     }
//     putchar('\n');
//     return;
// }

/* 
   fft(v,N):
   [0] If N==1 then return.
   [1] For k = 0 to N/2-1, let ve[k] = v[2*k]
   [2] Compute fft(ve, N/2);
   [3] For k = 0 to N/2-1, let vo[k] = v[2*k+1]
   [4] Compute fft(vo, N/2);
   [5] For m = 0 to N/2-1, do [6] through [9]
   [6]   Let w.re = cos(2*PI*m/N)
   [7]   Let w.im = -sin(2*PI*m/N)
   [8]   Let v[m] = ve[m] + w*vo[m]
   [9]   Let v[m+N/2] = ve[m] - w*vo[m]
 */
// void fft(complex_t *v, int n, complex_t *tmp) {
//     if(n>1) {			/* otherwise, do nothing and return */
//         int k,m;
//         complex_t z, w, *vo, *ve;
//         ve = tmp; 
//         vo = tmp+n/2;
//         for(k=0; k<n/2; k++) {
//             ve[k] = v[2*k];
//             vo[k] = v[2*k+1];
//         }
//         fft( ve, n/2, v );		/* FFT on even-indexed elements of v[] */
//         fft( vo, n/2, v );		/* FFT on odd-indexed elements of v[] */
//         for(m=0; m<n/2; m++) {
//             w.re = cos(2*PI*m/(double)n);
//             w.im = -sin(2*PI*m/(double)n);
//             z.re = w.re*vo[m].re - w.im*vo[m].im;	/* re(w*vo[m]) */
//             z.im = w.re*vo[m].im + w.im*vo[m].re;	/* im(w*vo[m]) */
//             v[  m  ].re = ve[m].re + z.re;
//             v[  m  ].im = ve[m].im + z.im;
//             v[m+n/2].re = ve[m].re - z.re;
//             v[m+n/2].im = ve[m].im - z.im;
//         }
//     }
//     return;
// }

/* 
   ifft(v,N):
   [0] If N==1 then return.
   [1] For k = 0 to N/2-1, let ve[k] = v[2*k]
   [2] Compute ifft(ve, N/2);
   [3] For k = 0 to N/2-1, let vo[k] = v[2*k+1]
   [4] Compute ifft(vo, N/2);
   [5] For m = 0 to N/2-1, do [6] through [9]
   [6]   Let w.re = cos(2*PI*m/N)
   [7]   Let w.im = sin(2*PI*m/N)
   [8]   Let v[m] = ve[m] + w*vo[m]
   [9]   Let v[m+N/2] = ve[m] - w*vo[m]
 */
// void ifft(complex_t *v, int n, complex_t *tmp) {
//     if(n>1) {			/* otherwise, do nothing and return */
//         int k,m;
//         complex_t z, w, *vo, *ve;
//         ve = tmp; vo = tmp+n/2;
//         for(k=0; k<n/2; k++) {
//             ve[k] = v[2*k];
//             vo[k] = v[2*k+1];
//         }
//         ifft( ve, n/2, v );		/* FFT on even-indexed elements of v[] */
//         ifft( vo, n/2, v );		/* FFT on odd-indexed elements of v[] */
//         for(m=0; m<n/2; m++) {
//             w.re = cos(2*PI*m/(double)n);
//             w.im = sin(2*PI*m/(double)n);
//             z.re = w.re*vo[m].re - w.im*vo[m].im;	/* re(w*vo[m]) */
//             z.im = w.re*vo[m].im + w.im*vo[m].re;	/* im(w*vo[m]) */
//             v[  m  ].re = ve[m].re + z.re;
//             v[  m  ].im = ve[m].im + z.im;
//             v[m+n/2].re = ve[m].re - z.re;
//             v[m+n/2].im = ve[m].im - z.im;
//         }
//     }
//     return;
// }

// int main(void) {
//     complex_t v[N], v1[N], scratch[N];
//     int k;

//     /* Fill v[] with a function of known FFT: */
//     for (k=0; k<N; k++) {
//         v[k].re = 0.125*cos(2*PI*k/(double)N);
//         v[k].im = 0.125*sin(2*PI*k/(double)N);
//         v1[k].re =  0.3*cos(2*PI*k/(double)N);
//         v1[k].im = -0.3*sin(2*PI*k/(double)N);
//     }
        
//     /* FFT, iFFT of v[]: */
//     print_vector("Orig", v, N);
//     fft( v, N, scratch );
//     print_vector(" FFT", v, N);
//     ifft( v, N, scratch );
//     print_vector("iFFT", v, N);

//     /* FFT, iFFT of v1[]: */
//     print_vector("Orig", v1, N);
//     fft( v1, N, scratch );
//     print_vector(" FFT", v1, N);
//     ifft( v1, N, scratch );
//     print_vector("iFFT", v1, N);

//     exit(EXIT_SUCCESS);
// }

