#include "../os/integer_maths.h"
#include "../os/hal_plat.h"   // dac_sample_stream_callback // This should live here btw..
#include "adcdac.h"
#include <string.h> // memset

typedef struct voice_s {
	struct voice_s *next;
    int a;
    int d;
    int16_t s;
    int r;
    dds_t *osc;
    int adsr_phase;
    int16_t envelope;
    uint8_t vol;
} voice_t;


#define VOICES (16)
#define FS (44100)
#define CYCLE_HZ (50)
#define FS_CYCLE_DIV ((FS) / (CYCLE_HZ))
#define BPM (450)
#define CYCLE_PER_BEAT (60 * (CYCLE_HZ) / BPM)

voice_t* voice[VOICES];
int cycle_to_beat;
int beatcount;
int sequence;


#define MAX_BEAT (64)
#define MAX_SEQUENCE (8)


int *wavetable[8];


// 0  - C
// 1  - C#
// 2  - D
// 3  - D#  sz
// 4  - E
// 5  - F
// 6  - F#
// 7  - G
// 8  - G#
// 9  - A
// 10 - A#  b
// 11 - B   h


int freq_lookup[][12] = {

        {33, 35, 37, 39, 41, 44, 46, 49, 52, 55, 58, 62},
		{65, 69, 73, 78, 82, 87, 92, 98, 104, 110, 117, 123},
		{131, 139, 147, 156, 165, 175, 185, 196, 208, 220, 233, 247},
		{262, 277, 294, 311, 330, 349, 370, 392, 415, 440, 466, 494},
		{523, 554, 587, 622, 659, 698, 740, 784, 831, 880, 932, 988},
		{1047, 1109, 1175, 1245, 1319, 1397, 1480, 1568, 1661, 1760, 1865, 1976}
};


voice_t* create_voice (int f, int a, int d, int16_t s, int r, uint8_t vol, const int* wt) {
	voice_t* v = (voice_t*)t_malloc(sizeof(voice_t));
	v->a = a+1;
	v->d = d+1;
	v->s = s;
	v->r = r+1;
	v->vol = vol;
	v->envelope = 0;
	v->adsr_phase = 0; // 0:A  1:D  2:R  3:end
	v->osc = dds_create(FS, f, wt);
	v->next = NULL;
	return v;
}


voice_t **sequences;

void push_voice (voice_t **head, voice_t *voice) {
	voice->next = *head;
	*head = voice;
}

voice_t* pop_voice (voice_t **head) {
	voice_t *voice = *head;
	if (*head) {
		*head = (*head)->next;
	}
	return voice;
}

voice_t** songaddr (voice_t **base, int seq, int beat) {
	return (base + beat + (MAX_BEAT * seq));
}



/* Tones */

void sinetone (int* p) {
    for (int i = 0; i != 256; i++) {
        p[i] = sin_func(i, 256);
    }
}

void noisetone (int* p) {
    for (int i = 0; i != 256; i++) {
        p[i] = (rnd_getter() % (magnitude_const() * 2)) - magnitude_const();
    }
}

void organ (int* p, int dc_length) {
    for (int i = 0; i != dc_length; i++) {
        p[i] = magnitude_const();
    }
    for (int i = dc_length; i != 256; i++) {
        p[i] = cos_func(i - dc_length, 256 - dc_length);
    }
}


void overdrive (int* p, int ovd) {
    for (int i = 0; i != 256; i++) {
        p[i] = p[i] * ovd / 128;
        if (p[i] > magnitude_const()) {p[i] = magnitude_const();}
        if (p[i] < -magnitude_const()) {p[i] = -magnitude_const();}
    }
}


void sqwave (int* p, int dc_length) {
    for (int i = 0; i != dc_length; i++) {
        p[i] = magnitude_const();
    }
    for (int i = dc_length; i != 256; i++) {
        p[i] = -magnitude_const();
    }
}


void ramp (int* p, int dc_length) {
    for (int i = 0; i != dc_length; i++) {
        p[i] = magnitude_const();
    }
    int incr = (magnitude_const() * 2) / (256 - dc_length);

    for (int i = dc_length; i != 256; i++) {
        p[i] = p[i-1] - incr;
    }
}




void parse_song (char* in) {

	int seq = 0;
	//int beat = 0;

	int a;
	int d;
	uint16_t s;
	int r;
	uint8_t vol;


    wavetable[0] = (int*)t_malloc(256 * sizeof(int));
    organ(wavetable[0], 160);
    overdrive(wavetable[0], 192);

    wavetable[1] = (int*)t_malloc(256 * sizeof(int));
    ramp(wavetable[1], 96);

    wavetable[2] = (int*)t_malloc(256 * sizeof(int));
    sqwave(wavetable[2], 224);

    wavetable[3] = (int*)t_malloc(256 * sizeof(int));
    noisetone(wavetable[3]);

	// Bassline
	a = 0; d = 6; s = 100; r = 2; vol = 120;
	const int* bass = wavetable[1];

	for (seq = 1; seq != MAX_SEQUENCE; seq++) {

        int subseq = 0;
        push_voice(songaddr(sequences, seq, subseq + 0), create_voice(freq_lookup[1][7], a, d, s, r, vol, bass));
        push_voice(songaddr(sequences, seq, subseq + 4), create_voice(freq_lookup[1][7], a, d, s, r, vol, bass));
        push_voice(songaddr(sequences, seq, subseq + 7), create_voice(freq_lookup[1][7], a, d, s, r, vol, bass));
        push_voice(songaddr(sequences, seq, subseq + 10), create_voice(freq_lookup[1][7], a, d, s, r, vol, bass));
        push_voice(songaddr(sequences, seq, subseq + 14), create_voice(freq_lookup[1][5], a, d, s, r, vol, bass));

        subseq += 16;
        push_voice(songaddr(sequences, seq, subseq + 0), create_voice(freq_lookup[0][10], a, d, s, r, vol, bass));
        push_voice(songaddr(sequences, seq, subseq + 4), create_voice(freq_lookup[0][10], a, d, s, r, vol, bass));
        push_voice(songaddr(sequences, seq, subseq + 7), create_voice(freq_lookup[0][10], a, d, s, r, vol, bass));
        push_voice(songaddr(sequences, seq, subseq + 10), create_voice(freq_lookup[1][0], a, d, s, r, vol, bass));
        push_voice(songaddr(sequences, seq, subseq + 14), create_voice(freq_lookup[1][2], a, d, s, r, vol, bass));

        subseq += 16;
        push_voice(songaddr(sequences, seq, subseq + 0), create_voice(freq_lookup[1][2], a, d, s, r, vol, bass));
        push_voice(songaddr(sequences, seq, subseq + 4), create_voice(freq_lookup[1][2], a, d, s, r, vol, bass));
        push_voice(songaddr(sequences, seq, subseq + 7), create_voice(freq_lookup[1][2], a, d, s, r, vol, bass));
        push_voice(songaddr(sequences, seq, subseq + 10), create_voice(freq_lookup[1][2], a, d, s, r, vol, bass));
        push_voice(songaddr(sequences, seq, subseq + 14), create_voice(freq_lookup[1][3], a, d, s, r, vol, bass));

        subseq += 16;
        push_voice(songaddr(sequences, seq, subseq + 0), create_voice(freq_lookup[1][5], a, d, s, r, vol, bass));
        push_voice(songaddr(sequences, seq, subseq + 4), create_voice(freq_lookup[1][5], a, d, s, r, vol, bass));
        push_voice(songaddr(sequences, seq, subseq + 7), create_voice(freq_lookup[1][5], a, d, s, r, vol, bass));
        push_voice(songaddr(sequences, seq, subseq + 10), create_voice(freq_lookup[1][2], a, d, s, r, vol, bass));
        push_voice(songaddr(sequences, seq, subseq + 14), create_voice(freq_lookup[1][5], a, d, s, r, vol, bass));
    }


    // Hihat
    a = 0; d = 3; s = 10; r = 0; vol = 15;
    const int* hihat = wavetable[3];

    for (seq = 1; seq != MAX_SEQUENCE; seq++) {
        int subseq = 0;
        push_voice(songaddr(sequences, seq, subseq + 2), create_voice(freq_lookup[1][10], a, d, s, r, vol, hihat));
        push_voice(songaddr(sequences, seq, subseq + 6), create_voice(freq_lookup[1][10], a, d, s, r, vol, hihat));
        push_voice(songaddr(sequences, seq, subseq + 10), create_voice(freq_lookup[1][10], a, d, s, r, vol, hihat));
        push_voice(songaddr(sequences, seq, subseq + 14), create_voice(freq_lookup[1][10], a, d, s, r, vol, hihat));
        subseq = +16;
        push_voice(songaddr(sequences, seq, subseq + 2), create_voice(freq_lookup[1][10], a, d, s, r, vol, hihat));
        push_voice(songaddr(sequences, seq, subseq + 6), create_voice(freq_lookup[1][10], a, d, s, r, vol, hihat));
        push_voice(songaddr(sequences, seq, subseq + 10), create_voice(freq_lookup[1][10], a, d, s, r, vol, hihat));
        push_voice(songaddr(sequences, seq, subseq + 14), create_voice(freq_lookup[1][10], a, d, s, r, vol, hihat));
        subseq += 16;
        push_voice(songaddr(sequences, seq, subseq + 2), create_voice(freq_lookup[1][10], a, d, s, r, vol, hihat));
        push_voice(songaddr(sequences, seq, subseq + 6), create_voice(freq_lookup[1][10], a, d, s, r, vol, hihat));
        push_voice(songaddr(sequences, seq, subseq + 10), create_voice(freq_lookup[1][10], a, d, s, r, vol, hihat));
        push_voice(songaddr(sequences, seq, subseq + 14), create_voice(freq_lookup[1][10], a, d, s, r, vol, hihat));
        subseq += 16;
        push_voice(songaddr(sequences, seq, subseq + 2), create_voice(freq_lookup[1][10], a, d, s, r, vol, hihat));
        push_voice(songaddr(sequences, seq, subseq + 6), create_voice(freq_lookup[1][10], a, d, s, r, vol, hihat));
        push_voice(songaddr(sequences, seq, subseq + 10), create_voice(freq_lookup[1][10], a, d, s, r, vol, hihat));
        push_voice(songaddr(sequences, seq, subseq + 14), create_voice(freq_lookup[1][10], a, d, s, r, vol, hihat));
    }
    vol = 10;
    for (seq = 2; seq != MAX_SEQUENCE; seq++) {
        int subseq = 0;
        push_voice(songaddr(sequences, seq, subseq + 3), create_voice(freq_lookup[1][10], a, d, s, r, vol, hihat));
        push_voice(songaddr(sequences, seq, subseq + 7), create_voice(freq_lookup[1][10], a, d, s, r, vol, hihat));
        push_voice(songaddr(sequences, seq, subseq + 11), create_voice(freq_lookup[1][10], a, d, s, r, vol, hihat));
        push_voice(songaddr(sequences, seq, subseq + 15), create_voice(freq_lookup[1][10], a, d, s, r, vol, hihat));
        subseq = +16;
        push_voice(songaddr(sequences, seq, subseq + 3), create_voice(freq_lookup[1][10], a, d, s, r, vol, hihat));
        push_voice(songaddr(sequences, seq, subseq + 7), create_voice(freq_lookup[1][10], a, d, s, r, vol, hihat));
        push_voice(songaddr(sequences, seq, subseq + 11), create_voice(freq_lookup[1][10], a, d, s, r, vol, hihat));
        push_voice(songaddr(sequences, seq, subseq + 15), create_voice(freq_lookup[1][10], a, d, s, r, vol, hihat));
        subseq += 16;
        push_voice(songaddr(sequences, seq, subseq + 3), create_voice(freq_lookup[1][10], a, d, s, r, vol, hihat));
        push_voice(songaddr(sequences, seq, subseq + 7), create_voice(freq_lookup[1][10], a, d, s, r, vol, hihat));
        push_voice(songaddr(sequences, seq, subseq + 11), create_voice(freq_lookup[1][10], a, d, s, r, vol, hihat));
        push_voice(songaddr(sequences, seq, subseq + 15), create_voice(freq_lookup[1][10], a, d, s, r, vol, hihat));
        subseq += 16;
        push_voice(songaddr(sequences, seq, subseq + 3), create_voice(freq_lookup[1][10], a, d, s, r, vol, hihat));
        push_voice(songaddr(sequences, seq, subseq + 7), create_voice(freq_lookup[1][10], a, d, s, r, vol, hihat));
        push_voice(songaddr(sequences, seq, subseq + 11), create_voice(freq_lookup[1][10], a, d, s, r, vol, hihat));
        push_voice(songaddr(sequences, seq, subseq + 15), create_voice(freq_lookup[1][10], a, d, s, r, vol, hihat));
    }


    // PP low
    a = 0; d = 2; s = 10; r = 0; vol = 60;// 60;
    const int* pp = wavetable[1];

    for (seq = 0; seq != 2; seq++) {
        int subseq = 0;
        for (int b = 0; b != 16; b++) {
            //if (!(*(songaddr(sequences, seq, subseq))))
                push_voice(songaddr(sequences, seq, subseq), create_voice(freq_lookup[1][7], a, d, s, r, vol, pp));
            subseq++;
        }
        for (int b = 0; b != 16; b++) {
            push_voice(songaddr(sequences, seq, subseq++), create_voice(freq_lookup[1][10], a, d, s, r, vol, pp));
        }
        for (int b = 0; b != 16; b++) {
            push_voice(songaddr(sequences, seq, subseq++), create_voice(freq_lookup[2][2], a, d, s, r, vol, pp));
        }
        for (int b = 0; b != 16; b++) {
            push_voice(songaddr(sequences, seq, subseq++), create_voice(freq_lookup[2][0], a, d, s, r, vol, pp));
        }
    }

    vol = 60;
    for (seq = 2; seq != MAX_SEQUENCE; seq++) {
        int subseq = 0;
        for (int b = 0; b != 16; b++) {
            push_voice(songaddr(sequences, seq, subseq++), create_voice(freq_lookup[2][7], a, d, s, r, vol, pp));
        }
        for (int b = 0; b != 16; b++) {
            push_voice(songaddr(sequences, seq, subseq++), create_voice(freq_lookup[1][10], a, d, s, r, vol, pp));
        }
        for (int b = 0; b != 16; b++) {
            push_voice(songaddr(sequences, seq, subseq++), create_voice(freq_lookup[2][2], a, d, s, r, vol, pp));
        }
        for (int b = 0; b != 16; b++) {
            push_voice(songaddr(sequences, seq, subseq++), create_voice(freq_lookup[2][5], a, d, s, r, vol, pp));
        }
    }


	// Solo
	a = 0; d = 2; s = 1200; r = 9; vol = 35;
	const int* solo = wavetable[1];

	for (seq = 0; seq != MAX_SEQUENCE; seq++) {

        int subseq = 0;
        push_voice(songaddr(sequences, seq, subseq + 0), create_voice(freq_lookup[3][10], a, d, s, r, vol, solo));
        push_voice(songaddr(sequences, seq, subseq + 2), create_voice(freq_lookup[3][9], a, d, s, r, vol, solo));
        push_voice(songaddr(sequences, seq, subseq + 4), create_voice(freq_lookup[3][10], a, d, s, r, vol, solo));
        push_voice(songaddr(sequences, seq, subseq + 6), create_voice(freq_lookup[3][7], a, d, s, r, vol, solo));
        push_voice(songaddr(sequences, seq, subseq + 8), create_voice(freq_lookup[3][10], a, d, s, r, vol, solo));
        push_voice(songaddr(sequences, seq, subseq + 10), create_voice(freq_lookup[3][9], a, d, s, r, vol, solo));
        push_voice(songaddr(sequences, seq, subseq + 12), create_voice(freq_lookup[3][10], a, d, s, r, vol, solo));
        push_voice(songaddr(sequences, seq, subseq + 14), create_voice(freq_lookup[3][7], a, d, s, r, vol, solo));

        subseq += 16;
        push_voice(songaddr(sequences, seq, subseq + 0), create_voice(freq_lookup[3][10], a, d, s, r, vol, solo));
        push_voice(songaddr(sequences, seq, subseq + 2), create_voice(freq_lookup[3][9], a, d, s, r, vol, solo));
        push_voice(songaddr(sequences, seq, subseq + 4), create_voice(freq_lookup[3][10], a, d, s, r, vol, solo));
        push_voice(songaddr(sequences, seq, subseq + 6), create_voice(freq_lookup[3][5], a, d, s, r, vol, solo));
        push_voice(songaddr(sequences, seq, subseq + 8), create_voice(freq_lookup[3][10], a, d, s, r, vol, solo));
        push_voice(songaddr(sequences, seq, subseq + 10), create_voice(freq_lookup[3][9], a, d, s, r, vol, solo));
        push_voice(songaddr(sequences, seq, subseq + 12), create_voice(freq_lookup[3][10], a, d, s, r, vol, solo));
        push_voice(songaddr(sequences, seq, subseq + 14), create_voice(freq_lookup[3][5], a, d, s, r, vol, solo));

        subseq += 16;
        push_voice(songaddr(sequences, seq, subseq + 0), create_voice(freq_lookup[3][9], a, d, s, r, vol, solo));
        push_voice(songaddr(sequences, seq, subseq + 2), create_voice(freq_lookup[3][7], a, d, s, r, vol, solo));
        push_voice(songaddr(sequences, seq, subseq + 4), create_voice(freq_lookup[3][9], a, d, s, r, vol, solo));
        push_voice(songaddr(sequences, seq, subseq + 6), create_voice(freq_lookup[3][5], a, d, s, r, vol, solo));
        push_voice(songaddr(sequences, seq, subseq + 8), create_voice(freq_lookup[3][9], a, d, s, r, vol, solo));
        push_voice(songaddr(sequences, seq, subseq + 10), create_voice(freq_lookup[3][7], a, d, s, r, vol, solo));
        push_voice(songaddr(sequences, seq, subseq + 12), create_voice(freq_lookup[3][9], a, d, s, r, vol, solo));
        push_voice(songaddr(sequences, seq, subseq + 14), create_voice(freq_lookup[3][5], a, d, s, r, vol, solo));

        subseq += 16;
        push_voice(songaddr(sequences, seq, subseq + 0), create_voice(freq_lookup[3][9], a, d, s, r, vol, solo));
        push_voice(songaddr(sequences, seq, subseq + 2), create_voice(freq_lookup[3][7], a, d, s, r, vol, solo));
        push_voice(songaddr(sequences, seq, subseq + 4), create_voice(freq_lookup[3][9], a, d, s, r, vol, solo));
        push_voice(songaddr(sequences, seq, subseq + 6), create_voice(freq_lookup[3][5], a, d, s, r, vol, solo));
        push_voice(songaddr(sequences, seq, subseq + 8), create_voice(freq_lookup[3][9], a, d, s, r, vol, solo));
        push_voice(songaddr(sequences, seq, subseq + 10), create_voice(freq_lookup[3][7], a, d, s, r, vol, solo));
        push_voice(songaddr(sequences, seq, subseq + 12), create_voice(freq_lookup[3][9], a, d, s, r, vol, solo));
        push_voice(songaddr(sequences, seq, subseq + 14), create_voice(freq_lookup[3][5], a, d, s, r, vol, solo));
    }

	// Organ
	a = 0; d = 6; s = 2000; r = 3; vol = 38;  // 32 sqarewave
	const int* organ = wavetable[0];
	for (seq = 2; seq != MAX_SEQUENCE; seq++) {

        int subseq = 0;
        push_voice(songaddr(sequences, seq, subseq + 0), create_voice(freq_lookup[2][7], a, d, s, r, vol, organ));
        push_voice(songaddr(sequences, seq, subseq + 0), create_voice(freq_lookup[2][10], a, d, s, r, vol, organ));
        push_voice(songaddr(sequences, seq, subseq + 0), create_voice(freq_lookup[3][2], a, d, s, r, vol, organ));

        push_voice(songaddr(sequences, seq, subseq + 4), create_voice(freq_lookup[2][7], a, d, s, r, vol, organ));
        push_voice(songaddr(sequences, seq, subseq + 4), create_voice(freq_lookup[2][10], a, d, s, r, vol, organ));
        push_voice(songaddr(sequences, seq, subseq + 4), create_voice(freq_lookup[3][2], a, d, s, r, vol, organ));

        push_voice(songaddr(sequences, seq, subseq + 8), create_voice(freq_lookup[2][7], a, d, s, r, vol, organ));
        push_voice(songaddr(sequences, seq, subseq + 8), create_voice(freq_lookup[2][10], a, d, s, r, vol, organ));
        push_voice(songaddr(sequences, seq, subseq + 8), create_voice(freq_lookup[3][2], a, d, s, r, vol, organ));

        push_voice(songaddr(sequences, seq, subseq + 11), create_voice(freq_lookup[2][7], a, d, s, r, vol, organ));
        push_voice(songaddr(sequences, seq, subseq + 11), create_voice(freq_lookup[2][10], a, d, s, r, vol, organ));
        push_voice(songaddr(sequences, seq, subseq + 11), create_voice(freq_lookup[3][2], a, d, s, r, vol, organ));

        push_voice(songaddr(sequences, seq, subseq + 14), create_voice(freq_lookup[2][7], a, d, s, r, vol, organ));
        push_voice(songaddr(sequences, seq, subseq + 14), create_voice(freq_lookup[2][10], a, d, s, r, vol, organ));
        push_voice(songaddr(sequences, seq, subseq + 14), create_voice(freq_lookup[3][3], a, d, s, r, vol, organ));

        subseq += 16;
        push_voice(songaddr(sequences, seq, subseq + 0), create_voice(freq_lookup[2][5], a, d, s, r, vol, organ));
        push_voice(songaddr(sequences, seq, subseq + 0), create_voice(freq_lookup[2][10], a, d, s, r, vol, organ));
        push_voice(songaddr(sequences, seq, subseq + 0), create_voice(freq_lookup[3][2], a, d, s, r, vol, organ));

        push_voice(songaddr(sequences, seq, subseq + 4), create_voice(freq_lookup[2][5], a, d, s, r, vol, organ));
        push_voice(songaddr(sequences, seq, subseq + 4), create_voice(freq_lookup[2][10], a, d, s, r, vol, organ));
        push_voice(songaddr(sequences, seq, subseq + 4), create_voice(freq_lookup[3][2], a, d, s, r, vol, organ));

        push_voice(songaddr(sequences, seq, subseq + 8), create_voice(freq_lookup[2][5], a, d, s, r, vol, organ));
        push_voice(songaddr(sequences, seq, subseq + 8), create_voice(freq_lookup[2][10], a, d, s, r, vol, organ));
        push_voice(songaddr(sequences, seq, subseq + 8), create_voice(freq_lookup[3][2], a, d, s, r, vol, organ));

        push_voice(songaddr(sequences, seq, subseq + 11), create_voice(freq_lookup[2][5], a, d, s, r, vol, organ));
        push_voice(songaddr(sequences, seq, subseq + 11), create_voice(freq_lookup[2][10], a, d, s, r, vol, organ));
        push_voice(songaddr(sequences, seq, subseq + 11), create_voice(freq_lookup[3][2], a, d, s, r, vol, organ));

        push_voice(songaddr(sequences, seq, subseq + 14), create_voice(freq_lookup[2][5], a, d, s, r, vol, organ));
        push_voice(songaddr(sequences, seq, subseq + 14), create_voice(freq_lookup[2][10], a, d, s, r, vol, organ));
        push_voice(songaddr(sequences, seq, subseq + 14), create_voice(freq_lookup[3][3], a, d, s, r, vol, organ));

        subseq += 16;
        push_voice(songaddr(sequences, seq, subseq + 0), create_voice(freq_lookup[2][5], a, d, s, r, vol, organ));
        push_voice(songaddr(sequences, seq, subseq + 0), create_voice(freq_lookup[2][9], a, d, s, r, vol, organ));
        push_voice(songaddr(sequences, seq, subseq + 0), create_voice(freq_lookup[3][2], a, d, s, r, vol, organ));

        push_voice(songaddr(sequences, seq, subseq + 4), create_voice(freq_lookup[2][5], a, d, s, r, vol, organ));
        push_voice(songaddr(sequences, seq, subseq + 4), create_voice(freq_lookup[2][9], a, d, s, r, vol, organ));
        push_voice(songaddr(sequences, seq, subseq + 4), create_voice(freq_lookup[3][2], a, d, s, r, vol, organ));

        push_voice(songaddr(sequences, seq, subseq + 8), create_voice(freq_lookup[2][5], a, d, s, r, vol, organ));
        push_voice(songaddr(sequences, seq, subseq + 8), create_voice(freq_lookup[2][9], a, d, s, r, vol, organ));
        push_voice(songaddr(sequences, seq, subseq + 8), create_voice(freq_lookup[3][2], a, d, s, r, vol, organ));

        push_voice(songaddr(sequences, seq, subseq + 11), create_voice(freq_lookup[2][5], a, d, s, r, vol, organ));
        push_voice(songaddr(sequences, seq, subseq + 11), create_voice(freq_lookup[2][9], a, d, s, r, vol, organ));
        push_voice(songaddr(sequences, seq, subseq + 11), create_voice(freq_lookup[3][2], a, d, s, r, vol, organ));

        push_voice(songaddr(sequences, seq, subseq + 14), create_voice(freq_lookup[2][5], a, d, s, r, vol, organ));
        push_voice(songaddr(sequences, seq, subseq + 14), create_voice(freq_lookup[2][9], a, d, s, r, vol, organ));
        push_voice(songaddr(sequences, seq, subseq + 14), create_voice(freq_lookup[3][3], a, d, s, r, vol, organ));

        subseq += 16;
        push_voice(songaddr(sequences, seq, subseq + 0), create_voice(freq_lookup[2][9], a, d, s, r, vol, organ));
        push_voice(songaddr(sequences, seq, subseq + 0), create_voice(freq_lookup[3][0], a, d, s, r, vol, organ));
        push_voice(songaddr(sequences, seq, subseq + 0), create_voice(freq_lookup[3][5], a, d, s, r, vol, organ));

        push_voice(songaddr(sequences, seq, subseq + 4), create_voice(freq_lookup[2][9], a, d, s, r, vol, organ));
        push_voice(songaddr(sequences, seq, subseq + 4), create_voice(freq_lookup[3][0], a, d, s, r, vol, organ));
        push_voice(songaddr(sequences, seq, subseq + 4), create_voice(freq_lookup[3][5], a, d, s, r, vol, organ));

        push_voice(songaddr(sequences, seq, subseq + 8), create_voice(freq_lookup[2][9], a, d, s, r, vol, organ));
        push_voice(songaddr(sequences, seq, subseq + 8), create_voice(freq_lookup[3][0], a, d, s, r, vol, organ));
        push_voice(songaddr(sequences, seq, subseq + 8), create_voice(freq_lookup[3][5], a, d, s, r, vol, organ));

        push_voice(songaddr(sequences, seq, subseq + 11), create_voice(freq_lookup[2][9], a, d, s, r, vol, organ));
        push_voice(songaddr(sequences, seq, subseq + 11), create_voice(freq_lookup[3][0], a, d, s, r, vol, organ));
        push_voice(songaddr(sequences, seq, subseq + 11), create_voice(freq_lookup[3][5], a, d, s, r, vol, organ));

        push_voice(songaddr(sequences, seq, subseq + 14), create_voice(freq_lookup[2][9], a, d, s, r, vol, organ));
        push_voice(songaddr(sequences, seq, subseq + 14), create_voice(freq_lookup[3][0], a, d, s, r, vol, organ));
        push_voice(songaddr(sequences, seq, subseq + 14), create_voice(freq_lookup[3][5], a, d, s, r, vol, organ));

    }

}



voice_t* add_voice (voice_t* vc) {
	int v;
	for (v = 0; v != VOICES; v++) {
		if (!(voice[v])) {
			voice[v] = vc;
			break;
		}
	}
	return vc;
}


void synth_play (void) {
	int run = 1;
	cycle_to_beat = 0;
	beatcount = 0;
	sequence = 0;

	int song_size = MAX_SEQUENCE * MAX_BEAT * sizeof(voice_t*);
	sequences = (voice_t**)t_malloc(song_size);

	memset(sequences, 0x00, song_size);

	parse_song(NULL);

	for (int i = 0; i != VOICES; i++) {
		voice[i] = NULL;
	}

	start_audio_out(FS);

	for (int i = 0; i != FS; i++) {
		int16_t s = 0;
		play_int16_sample(&s);
	}

	while (run) {
		run = 0;

		if (sequence < MAX_SEQUENCE) {
			run = 1;
		}
		if (run && (cycle_to_beat >= CYCLE_PER_BEAT)) {
			cycle_to_beat = 0;

			while (add_voice(pop_voice(songaddr(sequences, sequence, beatcount))));

			beatcount += 1;
		}

		if (beatcount >= MAX_BEAT) {
			beatcount = 0;
			sequence += 1;
		}

		// Playing FS_CYCLE_DIV samples
		for (int c = 0; c != FS_CYCLE_DIV; c++) {
			int mix = 0;
			for (int v = 0; v != VOICES; v++) {
				if (voice[v]) {
					int i;
					int q;
					dds_next_sample(voice[v]->osc, &i, &q);
					i *= (int)(voice[v]->envelope);
					i *= voice[v]->vol;
					mix += (i / 128);
				}
			}
			int16_t sampl = (int16_t) (mix / magnitude_const());

			play_int16_sample(&sampl);

		}

		// ADSR engine
		for (int v = 0; v != VOICES; v++) {
			if (voice[v]) {
				run = 1;

				switch (voice[v]->adsr_phase) {
				  case 0: // == Attack ==
					if (voice[v]->envelope >= magnitude_const()) {
						voice[v]->adsr_phase += 1;
					} else {
						voice[v]->envelope += (magnitude_const() / voice[v]->a);
					}
					break;
				  case 1: // == Decay ==
					if (voice[v]->envelope <= voice[v]->s) {
						voice[v]->adsr_phase += 1;
					} else {
						voice[v]->envelope -= (( magnitude_const() - voice[v]->s) / voice[v]->d);
					}
                    break;
				  case 2: // == Release ==
					if (voice[v]->envelope <= 0) {
						voice[v]->adsr_phase += 1;
					} else {
						voice[v]->envelope -= (voice[v]->s / voice[v]->r);
					}
					break;
				  default: // == Done ==
					dds_destroy(voice[v]->osc);
					t_free(voice[v]);
					voice[v] = NULL;
					break;
				}
			}
		}
		cycle_to_beat += 1;
	}

	t_free(sequences);
	stop_audio_out();
}

