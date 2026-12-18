
#include <string.h> // memcpy
#include <stdio.h> // sprintf
#include "os/hal_plat.h" // HAL
#include "os/commands.h"
#include "os/globals.h"
#include "os/resource.h"
#include "os/parser.h"
#include "os/fatsmall_fs.h"
#include "instances.h"
#include "bioscalls.h"
#include "cpuutils.h"
#include "malloc.h"
#include "os/terminal_input.h"


extern unsigned int brk__;
extern int ticks;

#define BDA_SEG (0x0040)
#define BDA_DS  (0x00F0)

/* ======================================================================== */
// These funcitons are called by ISR, DS must be retrieved from BDA

void _increment_ticks_ (void) {
    unsigned int ds = far_read(BDA_SEG, (void*)BDA_DS); // Placing DS from BDA
    far_write(ds, (void*)&ticks, far_read(ds, (void*)&ticks) + 1);
}

/* This is necessary because IRET would come before restoring the stack */
void _INT1Ch_isr_ (void) {
    _increment_ticks_();
    asm volatile("iret");
}


void _INT1Bh_isr_ (void) {
    //_bios_break_();
    bios_putch('#');
    asm volatile("iret");
}

/* ======================================================================== */


char get_online_char (void) {
    char c = (char)bios_getch();
    return c;
}

int wait_online_char (int timeout) {
    return 0;
}


void put_online_char (char c) {
    int ch = (int)c;
    bios_putch(ch);
    if (c == '\n') {
        ch = '\r';
        bios_putch(ch);
    }
}


#define RAMDRIVE_PAGE (128)
#define RAMDRIVE_SIZE (16384)
#define RAMDRIVE_MAX_PAGEADDRESS ((RAMDRIVE_SIZE) / (RAMDRIVE_PAGE))


int
ramdrive_read_page (blockdevice_t* blockdevice, int pageaddress) {
	if (pageaddress >= RAMDRIVE_MAX_PAGEADDRESS) {
		return 0;
	}
    far_memcpy(get_ds(), blockdevice->buffer, blockdevice->context, (pageaddress * RAMDRIVE_PAGE), RAMDRIVE_PAGE);
	return RAMDRIVE_PAGE;
}


int
ramdrive_write_page (blockdevice_t* blockdevice, int pageaddress) {
	if (pageaddress >= RAMDRIVE_MAX_PAGEADDRESS) {
		return 0;
	}
    far_memcpy(blockdevice->context, (pageaddress * RAMDRIVE_PAGE), get_ds(), blockdevice->buffer, RAMDRIVE_PAGE);
	return RAMDRIVE_PAGE;
}


int main (void) {

  far_write(BDA_SEG, (void*)BDA_DS, get_ds()); // Saving DS in BDA

  install_int_vector(0x1B, get_cs(), (void*)_INT1Bh_isr_); // 1Bh BIOS interrupt, Ctrl+Brk
  install_int_vector(0x1C, get_cs(), (void*)_INT1Ch_isr_); // 1Ch BIOS interrupt, 18.2 Hz timer

  console_printf_e("Init ... ");

  scheduler = scheduler_create();
  if (!scheduler) {
	  console_printf("scheduler init error");
	  cpu_halt();
  }

  blockdevice_t *ramdrive = blockdevice_create(RAMDRIVE_PAGE,
                                               RAMDRIVE_MAX_PAGEADDRESS,
                                               ramdrive_read_page,
                                               ramdrive_write_page,
                                               get_ds() + 0x1000); // Next adjacent segment
  if (!ramdrive) {
	  console_printf("RAMDRIVE init error");
	  cpu_halt();
  }

  fs_t *ramfs = fs_create(ramdrive);
  if (!ramfs) {
      console_printf("ramFS init error");
      cpu_halt();
  }
  fs_format(ramfs, 16); // Always format the ramdrive at each stratup


  fs = fs_broker_create();
  if (!fs) {
	  console_printf("FSbroker init error");
	  cpu_halt();
  }

  program = program_create(24, 80); // 24 lines, 80 characters
  if (!program) {
      console_printf("program init error");
      cpu_halt();
  }


  terminal_input_t* terminal = terminal_input_create(get_online_char,
                                                     wait_online_char,
                                                     put_online_char,
                                                     1,
                                                     80); // IBM PC baby
  if (!terminal) {
        console_printf("terminal init error");
        cpu_halt();
  }

  generic_fs_t *devfs = generic_fs_create();
  if (!devfs) {
	  console_printf("devfs init error");
	  cpu_halt();
  }

  generic_file_t *nullfile = generic_file_create ("null", NULL,
													  nullfile_open,
													  nullfile_close,
													  nullfile_read,
													  nullfile_watch_read,
													  nullfile_write);

  if (generic_fs_register_file(devfs, nullfile) < 0) {
	  console_printf("file reg error");
	  cpu_halt();
  }

  generic_file_t *confile = generic_file_create ("con", terminal,
													  nullfile_open,
													  nullfile_close,
													  consolefile_readline_canonical,
													  consolefile_watch_read,
													  consolefile_write);

  if (generic_fs_register_file(devfs, confile) < 0) {
	  console_printf("file reg error");
	  cpu_halt();
  }

  fs_broker_register_fs(fs,
                        ramfs,
						'M',
                        (int (*)(void*, char*, int)) fs_open,
						(void (*) (void*, int)) fs_close,
						(void (*) (void*, int)) fs_rewind,
						(int (*) (void*, int, char*, int)) fs_read,
						(int (*) (void*, int, int)) fs_watch_read,
						(int (*) (void*, int, char*, int)) fs_write,
						(int (*) (void*, char*)) fs_delete,
						(int (*) (void*)) fs_opendir,
						(int (*) (void*, char**, int*)) fs_walkdir,
						(int (*) (void*)) fs_closedir);

  fs_broker_register_fs(fs,
                        devfs,
						'D',
                        (int (*)(void*, char*, int)) generic_fs_open,
						(void (*) (void*, int)) generic_fs_close,
						(void (*) (void*, int)) generic_fs_rewind,
						(int (*) (void*, int, char*, int)) generic_fs_read,
						(int (*) (void*, int, int)) generic_fs_watch_read,
						(int (*) (void*, int, char*, int)) generic_fs_write,
						(int (*) (void*, char*)) generic_fs_delete,
						(int (*) (void*)) generic_fs_opendir,
						(int (*) (void*, char**, int*)) generic_fs_walkdir,
						(int (*) (void*)) generic_fs_closedir);



  setup_commands();
  setup_persona_commands();


  program_ip = 0;
  program_run = 0;
  subroutine_sp = 0;
  iostack = NULL;
  int fcon = open_f(fs, "D:con", 0);
  if (fcon < 0) {
	  console_printf("conio file error");
	  cpu_halt();
  }
  stdiostack_push(&iostack, fcon, fcon, fcon);

  console_printf("done. Heap: %i bytes.", heap_free_bytes());

  command_line_loop();
  console_printf("\nDone");

  return 0;
}

