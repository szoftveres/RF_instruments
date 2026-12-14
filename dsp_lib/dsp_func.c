#include "dsp_func.h"
#include "../os/hal_plat.h" // t_malloc
#include <string.h> // memset
#include <limits.h> //int max and int min

const uint8_t hamming256[256] = {
    0, 1, 1, 2, 1, 2, 2, 3, 1, 2, 2, 3, 2, 3, 3, 4,
    1, 2, 2, 3, 2, 3, 3, 4, 2, 3, 3, 4, 3, 4, 4, 5,
    1, 2, 2, 3, 2, 3, 3, 4, 2, 3, 3, 4, 3, 4, 4, 5,
    2, 3, 3, 4, 3, 4, 4, 5, 3, 4, 4, 5, 4, 5, 5, 6,
    1, 2, 2, 3, 2, 3, 3, 4, 2, 3, 3, 4, 3, 4, 4, 5,
    2, 3, 3, 4, 3, 4, 4, 5, 3, 4, 4, 5, 4, 5, 5, 6,
    2, 3, 3, 4, 3, 4, 4, 5, 3, 4, 4, 5, 4, 5, 5, 6,
    3, 4, 4, 5, 4, 5, 5, 6, 4, 5, 5, 6, 5, 6, 6, 7,
    1, 2, 2, 3, 2, 3, 3, 4, 2, 3, 3, 4, 3, 4, 4, 5,
    2, 3, 3, 4, 3, 4, 4, 5, 3, 4, 4, 5, 4, 5, 5, 6,
    2, 3, 3, 4, 3, 4, 4, 5, 3, 4, 4, 5, 4, 5, 5, 6,
    3, 4, 4, 5, 4, 5, 5, 6, 4, 5, 5, 6, 5, 6, 6, 7,
    2, 3, 3, 4, 3, 4, 4, 5, 3, 4, 4, 5, 4, 5, 5, 6,
    3, 4, 4, 5, 4, 5, 5, 6, 4, 5, 5, 6, 5, 6, 6, 7,
    3, 4, 4, 5, 4, 5, 5, 6, 4, 5, 5, 6, 5, 6, 6, 7,
    4, 5, 5, 6, 5, 6, 6, 7, 5, 6, 6, 7, 6, 7, 7, 8
};


const uint8_t hamming_7_4_encode[] = {
		0x00, 0x71, 0x62, 0x13, 0x54, 0x25, 0x36, 0x47,
		0x38, 0x49, 0x5A, 0x2B, 0x6C, 0x1D, 0x0E, 0x7F
};


const uint8_t hamming_7_4_decode[] = {
	    0x00, 0x00, 0x00, 0x03, 0x00, 0x05, 0x0E, 0x07,
	    0x00, 0x09, 0x0E, 0x0B, 0x0E, 0x0D, 0x0E, 0x0E,
	    0x00, 0x03, 0x03, 0x03, 0x04, 0x0D, 0x06, 0x03,
	    0x08, 0x0D, 0x0A, 0x03, 0x0D, 0x0D, 0x0E, 0x0D,
	    0x00, 0x05, 0x02, 0x0B, 0x05, 0x05, 0x06, 0x05,
	    0x08, 0x0B, 0x0B, 0x0B, 0x0C, 0x05, 0x0E, 0x0B,
	    0x08, 0x01, 0x06, 0x03, 0x06, 0x05, 0x06, 0x06,
	    0x08, 0x08, 0x08, 0x0B, 0x08, 0x0D, 0x06, 0x0F,
	    0x00, 0x09, 0x02, 0x07, 0x04, 0x07, 0x07, 0x07,
	    0x09, 0x09, 0x0A, 0x09, 0x0C, 0x09, 0x0E, 0x07,
	    0x04, 0x01, 0x0A, 0x03, 0x04, 0x04, 0x04, 0x07,
	    0x0A, 0x09, 0x0A, 0x0A, 0x04, 0x0D, 0x0A, 0x0F,
	    0x02, 0x01, 0x02, 0x02, 0x0C, 0x05, 0x02, 0x07,
	    0x0C, 0x09, 0x02, 0x0B, 0x0C, 0x0C, 0x0C, 0x0F,
	    0x01, 0x01, 0x02, 0x01, 0x04, 0x01, 0x06, 0x0F,
	    0x08, 0x01, 0x0A, 0x0F, 0x0C, 0x0F, 0x0F, 0x0F
};


const int sinewave[] = {
        0,          6,         13,         19,
       25,         31,         37,         44,
       50,         56,         62,         68,
       74,         80,         86,         92,
       98,        103,        109,        115,
      120,        126,        131,        136,
      142,        147,        152,        157,
      162,        167,        171,        176,
      180,        185,        189,        193,
      197,        201,        205,        208,
      212,        215,        219,        222,
      225,        228,        231,        233,
      236,        238,        240,        242,
      244,        246,        247,        249,
      250,        251,        252,        253,
      254,        254,        255,        255,
      255,        255,        255,        254,
      254,        253,        252,        251,
      250,        249,        247,        246,
      244,        242,        240,        238,
      236,        233,        231,        228,
      225,        222,        219,        215,
      212,        208,        205,        201,
      197,        193,        189,        185,
      180,        176,        171,        167,
      162,        157,        152,        147,
      142,        136,        131,        126,
      120,        115,        109,        103,
       98,         92,         86,         80,
       74,         68,         62,         56,
       50,         44,         37,         31,
       25,         19,         13,          6,
        0,         -6,        -13,        -19,
      -25,        -31,        -37,        -44,
      -50,        -56,        -62,        -68,
      -74,        -80,        -86,        -92,
      -98,       -103,       -109,       -115,
     -120,       -126,       -131,       -136,
     -142,       -147,       -152,       -157,
     -162,       -167,       -171,       -176,
     -180,       -185,       -189,       -193,
     -197,       -201,       -205,       -208,
     -212,       -215,       -219,       -222,
     -225,       -228,       -231,       -233,
     -236,       -238,       -240,       -242,
     -244,       -246,       -247,       -249,
     -250,       -251,       -252,       -253,
     -254,       -254,       -255,       -255,
     -255,       -255,       -255,       -254,
     -254,       -253,       -252,       -251,
     -250,       -249,       -247,       -246,
     -244,       -242,       -240,       -238,
     -236,       -233,       -231,       -228,
     -225,       -222,       -219,       -215,
     -212,       -208,       -205,       -201,
     -197,       -193,       -189,       -185,
     -180,       -176,       -171,       -167,
     -162,       -157,       -152,       -147,
     -142,       -136,       -131,       -126,
     -120,       -115,       -109,       -103,
      -98,        -92,        -86,        -80,
      -74,        -68,        -62,        -56,
      -50,        -44,        -37,        -31,
      -25,        -19,        -13,         -6
};


#define LOOKUP_LEN    (sizeof(sinewave)/sizeof(sinewave[0]))


int sin_func (int n, int samples) {
    return sinewave[((n * LOOKUP_LEN) / samples) % LOOKUP_LEN];
}


int cos_func (int n, int samples) {
    return sinewave[(((n * LOOKUP_LEN) / samples) + (LOOKUP_LEN / 4)) % LOOKUP_LEN];
}


int raised_cos_window (int n, int samples) {
	return -cos_func(n, samples-1) + 2047;
}


int sine_window (int n, int samples) {
	return sin_func(n, (samples-1) * 2);
}


int sinc_func (int n, int samples) {
	if (n) {
		return (sin_func(n, samples) / n);
	} else {
		return (sin_func(n+1, samples) * ((samples * 2)+1) / (samples * 2));  // XXX this is not correct
	}
}


/* Discrete Fourier Transform of real waveform */
void dft_bucket (int *in, int *i_out, int *q_out, int bucket, int length) {
    int sample;

	*i_out = 0;
    *q_out = 0;

	for (sample = 0; sample != length; sample++) {
		 int s_idx = (bucket * sample) % length;

		 *i_out += ((in[sample] * cos_func(s_idx, length)) / MAGNITUDE_CONST);
		 *q_out -= ((in[sample] * sin_func(s_idx, length)) / MAGNITUDE_CONST);
	 }
	 *i_out /= length;
	 *q_out /= length;
}


/* Complex Discrete Fourier Transform */
void dft_bucket_iq (int *in_i, int *in_q, int *i_out, int *q_out, int bucket, int length) {
    int sample;

	*i_out = 0;
    *q_out = 0;

	for (sample = 0; sample != length; sample++) {
		 int s_idx = (bucket * sample) % length;

		 *i_out += (in_i[sample] * cos_func(s_idx, length));
		 *i_out += (in_q[sample] * sin_func(s_idx, length));
		 *q_out -= (in_i[sample] * sin_func(s_idx, length));
		 *q_out += (in_q[sample] * cos_func(s_idx, length));
	 }
	 *i_out /= (length * MAGNITUDE_CONST);
	 *q_out /= (length * MAGNITUDE_CONST);
}


/* Complex Discrete Inverse Fourier Transform */
void ift_sample_iq (int *in_i, int *in_q, int *i_out, int *q_out, int sample, int length) {
    int bucket;

	*i_out = 0;
    *q_out = 0;

	for (bucket = 0; bucket != length; bucket++) {
		 int s_idx = (sample * bucket) % length;

		 *i_out += (in_i[bucket] * cos_func(s_idx, length));
		 *i_out -= (in_q[bucket] * sin_func(s_idx, length));
		 *q_out += (in_i[bucket] * sin_func(s_idx, length));
		 *q_out += (in_q[bucket] * cos_func(s_idx, length));
	 }
	 *i_out /= length;
	 *q_out /= length;
}


/* ================================ */


dds_t* dds_create (int fs, int fc, const int *wavetable) {
	dds_t *instance = (dds_t*) t_malloc(sizeof(dds_t));
	if (!instance) {
		return NULL;
	}
    instance->phaseshift = (uint32_t)((((uint64_t)fc) << 32) / (uint64_t)fs);
	instance->wavetable = wavetable;
	dds_reset(instance);
	return instance;
}

/*
dds_t* dds_create_f (float fs, float fc, const int *wavetable) {
    dds_t *instance = (dds_t*) t_malloc(sizeof(dds_t));
    if (!instance) {
        return NULL;
    }
    instance->phaseshift = (uint32_t)((((double)fc) * 4294967296.0) / (double)fs);
    instance->wavetable = wavetable;
    dds_reset(instance);
    return instance;
}
*/

void dds_destroy (dds_t* instance) {
	if (instance) {
		t_free(instance);
	}
}

void dds_set (dds_t* instance, uint8_t shift) {
    instance->phaseaccumulator = ((uint32_t)shift) << 24;
}

void dds_reset (dds_t* instance) {
	instance->phaseaccumulator = 0;
}

void dds_next_sample (dds_t* instance, int *i, int *q) {
	*q = instance->wavetable[(instance->phaseaccumulator) >> 24];
	*i = instance->wavetable[(instance->phaseaccumulator + 0x40000000) >> 24];
	instance->phaseaccumulator += instance->phaseshift;
}

/* ================================ */

int fir_normf (int tap[], int taps) {
    int n = 0;
    for (int i = 0; i != taps; i++) {
        n += tap[i];
    }
    return n;
}


int fir_ntaps (int n, int bf) {
    return (2 * n * bf) - 1;
}


int* fir_create_taps (int n, int bf) {
    int* tap;
    int taps = fir_ntaps(n, bf);
    int centertap = taps / 2;
    tap = (int*)t_malloc(taps * sizeof(int));
    for (int i = 0; i != centertap + 1; i++) {
        tap[centertap+i] = sinc_func(i, n*2);
        tap[centertap-i] = sinc_func(i, n*2);
    }
    return tap;
}


int fir_work (int buf[], int tap[], int taps, int dec) {
    int result = 0;
    for (int t = 0; t != taps; t += 1) {
        result += buf[t] * tap[t];
    }
    memmove(buf, &(buf[dec]), (taps-dec)*sizeof(int));
    return result;
}


