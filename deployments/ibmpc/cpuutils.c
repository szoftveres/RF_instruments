#include "cpuutils.h"

typedef struct int_vect_s {
    void            *ip;
    unsigned int    seg;
} int_vect_t;

/* Address of interrupt vector */
#define INT_TO_VECT_ADDR(i) ((void*)((i) << 2))


void
install_int_vector (int num, unsigned int handler_seg, void* handler_ip) {
    int_vect_t  vect;

    vect.ip = handler_ip;
    vect.seg = handler_seg;
    far_memcpy(0x0000, INT_TO_VECT_ADDR(num), get_ss(), &vect, sizeof(vect));
}

