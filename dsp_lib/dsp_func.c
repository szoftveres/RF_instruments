#include "dsp_func.h"
#include "../os/hal_plat.h" // t_malloc
#include "../os/integer_maths.h" // sin / cos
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


