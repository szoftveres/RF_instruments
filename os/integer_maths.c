#include "integer_maths.h"
#include "hal_plat.h" // t_malloc
#include <string.h> // memset
#include <limits.h> //int max and int min
#include "globals.h" // stdio

// Searching for the square root by successive approximation

int isqrt (int y) {
    int sar = 0x00008000;
    int res = 0;

    while (sar) {
        res |= sar;
        if ((res * res) > y) {
            res &= (~sar);
        }
        sar >>= 1;
    }
    return res;
}


// Amplitude dB ratio; ret = 20 * log10(hi / lo)
// For power, divide retval by 2

static int db_lookup[] = {89, 79, 71, 63, 56, 50, 45, 40, 35, 32, 28, 25, 22, 20, 18, 16, 14, 13, 11};

int ampldb (int lo, int hi) {
    int db = 0;

    if ((!lo) || (lo > hi)) {
        return INT_MAX;
    }

    // Bringing 'lo' within 20 dB of 'hi'
    while ((lo * 10) <= hi) {
        lo *= 10;
        db += 20;
    }

    // Normalizing
    while (hi > (INT_MAX / 100)) {
        hi /= 2;
        lo /= 2;
    }

    hi *= 10;

    for (int i = 0; i != sizeof(db_lookup)/sizeof(db_lookup[0]); i++) {
        if (lo * db_lookup[i] < hi) { db += 1;}
    }

    return db;
}


int magnitude (int i, int q) {
	return isqrt((i * i) + (q * q));
}


/* ================================ */


void cplx_mul (int *i, int *q, int i_b, int q_b, int norm) {
    if ((*i > 49151) || (*q > 49151) || (*i < -49152) || (*q < -49152)) {
        printf_f(STDERR, "mul 1 overflow");
    }
    if ((i_b > 49151) || (q_b > 49151) || (i_b < -49152) || (q_b < -49152)) {
        printf_f(STDERR, "mul 2 overflow");
    }
    int dst_i = (*i * i_b) - (*q * q_b);
    int dst_q = (*i * q_b) + (*q * i_b);
    *i = dst_i / norm;
    *q = dst_q / norm;
}

void cplx_div (int *i, int *q, int i_b, int q_b, int norm) {
    int dst_i = ((*i * i_b) + (*q * q_b)) / ((i_b * i_b) + (q_b * q_b));
    int dst_q = ((*q * i_b) - (*i * q_b)) / ((i_b * i_b) + (q_b * q_b));
    *i = dst_i / norm;
    *q = dst_q / norm;
}

int cplx_inv (int *i, int *q, int norm) {

    if ((*i > 49151) || (*q > 49151) || (*i < -49152) || (*q < -49152)) {
        printf_f(STDERR, "inv overflow");
    }

    int d = ((*i * *i) + (*q * *q));
    if (!d) {
        return -1;
    }
    *i = (*i * norm) / d;
    *q = -(*q * norm) / d;
    return 0;
}

/* ================================ */


uint16_t crc16 (uint8_t byte[], int len) {
    uint16_t crc = 0;

    for (int n = 0; n != len; n++) {
        crc ^= ((uint16_t)byte[n]) << 8;

        for (int i = 0; i != 8; i++) {
            crc <<= 1;
            if (crc & 0x8000) {
                crc ^= 0xac9a;  // generator polynomial
            }
        }
    }
    return crc;
}


uint8_t scrambler8 (uint8_t *core, uint8_t c) {
    int cycles = 8;
    while (cycles--) {
        *core = ((*core) << 1) + ((((*core) >> 3) ^ ((*core) >> 6)) & 0x01);
    }
    return (c ^ (*core));
}

/* =========== */

moving_sum_t* moving_sum_create (int len) {
	moving_sum_t *instance = (moving_sum_t*) t_malloc(sizeof(moving_sum_t));
	if (!instance) {
		return NULL;
	}
    instance->queue = (int*)t_malloc(sizeof(int) * len);
	memset(instance->queue, 0x00, sizeof(int) * len);

	instance->len = len;
	instance->p = 0;
	instance->sum = 0;
	return instance;
}


void moving_sum_destroy (moving_sum_t* instance) {
	if (instance) {
		t_free(instance->queue);
		t_free(instance);
	}
}


int moving_average (moving_sum_t* instance, int val) {
	instance->sum -= instance->queue[instance->p];
	instance->queue[instance->p] = val;
	instance->sum += val;
	instance->p = (instance->p + 1) % instance->len;
	return instance->sum / instance->len;
}

int moving_sum (moving_sum_t* instance, int val) {
	instance->sum -= instance->queue[instance->p];
	instance->queue[instance->p] = val;
	instance->sum += val;
	instance->p = (instance->p + 1) % instance->len;
	return instance->sum;
}

int delayline (moving_sum_t* instance, int val) {
	int tailv = instance->queue[instance->p];
	instance->queue[instance->p] = val;
	instance->p = (instance->p + 1) % instance->len;
	return tailv;
}
