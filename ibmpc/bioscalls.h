#ifndef _BIOS_H_
#define _BIOS_H_


extern void bios_putch (int c);

extern int bios_getch (void);

extern int bios_get_ram (void);

extern int bios_disk_reset (void);
extern int bios_disk_read_chs (int c, int h, int s, void* buf);


#endif
