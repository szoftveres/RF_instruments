#ifndef __INTEGER_MATHS_H__
#define __INTEGER_MATHS_H__

#include <stdint.h> // uint32_t

int isqrt (int y);
int ampldb (int lo, int hi);

int magnitude (int i, int q);

extern const int sinewave[];
#define MAGNITUDE_CONST (256)

int sin_func (int n, int samples);
int cos_func (int n, int samples);
int raised_cos_window (int n, int samples);
int sine_window (int n, int samples);
int sinc_func (int n, int samples);

void dft_bucket (int *in, int *i_out, int *q_out, int bucket, int length);
void dft_bucket_iq (int *in_i, int *in_q, int *i_out, int *q_out, int bucket, int length);
void ift_sample_iq (int *in_i, int *in_q, int *i_out, int *q_out, int sample, int length);


void cplx_mul (int *i, int *q, int i_b, int q_b, int norm);
void cplx_div (int *i, int *q, int i_b, int q_b, int norm);
int cplx_inv (int *i, int *q, int norm);

uint16_t crc16 (uint8_t byte[], int len);

uint8_t scrambler8 (uint8_t *core, uint8_t c);

typedef struct moving_sum_s {
    int len;
    int p;
    int *queue;
    int sum;
} moving_sum_t;

moving_sum_t* moving_sum_create (int len);
void moving_sum_destroy (moving_sum_t* instance);
int moving_average (moving_sum_t* instance, int val);
int moving_sum (moving_sum_t* instance, int val);
int delayline (moving_sum_t* instance, int val);

#endif
