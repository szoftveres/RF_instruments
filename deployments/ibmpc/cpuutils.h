#ifndef _CPUUTILS_H_
#define _CPUUTILS_H_

extern unsigned int get_cs (void);

extern unsigned int get_ds (void);

extern unsigned int get_ss (void);

extern unsigned int inb (int addr);
extern void outb (int addr, int b);

extern void cli (void);
extern void sti (void);

extern void pic_eoi (void);

extern void far_memcpy (unsigned int dst_seg,
                        void* dst_addr,
                        unsigned int src_seg,
                        void* src_addr,
                        int bytes);

unsigned int far_read (unsigned int seg, void* addr);
void far_write (unsigned int seg, void* addr, unsigned int data);

void
install_int_vector (int num, unsigned int handler_seg, void* handler_ip);

#endif
