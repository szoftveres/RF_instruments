#ifndef __DSP_FUNC_H__
#define __DSP_FUNC_H__

#include <stdint.h> // uint32_t

extern const uint8_t hamming256[];
extern const uint8_t hamming_7_4_encode[];
extern const uint8_t hamming_7_4_decode[];


typedef struct dds_s {
    uint32_t    phaseshift;
    uint32_t    phaseaccumulator;
    const int   *wavetable;
} dds_t;


dds_t* dds_create (int fs, int fc, const int *wavetable);
dds_t* dds_create_f (float fs, float fc, const int *wavetable);
void dds_destroy (dds_t* instance);
void dds_set (dds_t* instance, uint8_t shift);
void dds_reset (dds_t* instance);
void dds_next_sample (dds_t* instance, int *i, int *q);

int fir_normf (int tap[], int taps);
int fir_work (int buf[], int tap[], int taps, int dec);
int fir_ntaps (int n, int bf);
int* fir_create_taps (int n, int bf);

#endif
