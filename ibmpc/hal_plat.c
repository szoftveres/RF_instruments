#include "os/hal_plat.h"
#include "strlib.h"
#include "malloc.h"


volatile int ticks = 0;


int ticks_getter (void) {
	return ticks;
}


int rnd_setter (int rand_set) {
	return 1;
}

int rnd_getter (void) {
	return 1;
}


void ledon (void) {
	;
}

void ledoff (void) {
	;
}


void delay_ms (uint32_t delay) {
    int ticknow;
    int tickfuture = ticks + ((int)delay/55);

    do {
        ticknow = ticks;
    } while (ticknow < tickfuture);

    return;
}


void ledflash (int n) {
}

int switchbreak (void) {
    return 0;
}

int bios_putch(int);

void console_putchar (const unsigned char c) {
    int chi = c;
    bios_putch(chi);
}

void console_printf (const char* fmt, ...) {
    char buf[128];
    char *bufp = buf;
    va_list ap;
    va_start(ap, fmt);
    vsprintf(buf, fmt, ap);
    va_end(ap);

    while (*bufp) {
        console_putchar(*bufp);
        bufp += 1;
    }
    console_putchar('\r');
    console_putchar('\n');
}


int console_printf_e (const char* fmt, ...) {
    char buf[128];
    char *bufp = buf;
    int n;
    va_list ap;
    va_start(ap, fmt);
    n = vsprintf(buf, fmt, ap);
    va_end(ap);

    while (*bufp) {
        console_putchar(*bufp);
        bufp += 1;
    }
    return n;
}


uint32_t u32_swap_endian (uint32_t n) {
	return (((n & 0xFF) << 24) +
			((n & 0xFF00) << 8) +
		    ((n & 0xFF0000) >> 8) +
		    ((n & 0xFF000000) >> 24));
}


static int chunks = 0;

void *t_malloc (size_t size) {
	void *p = malloc(size);
	if (p) {
		chunks += 1;
	} else {
		console_printf("t_malloc fail size:%i chunks:%i", size, chunks);
		while (1) {cpu_halt();}
	}
	return p;
}

char *t_strdup (const char *c) {
	char *p = strdup(c);
	if (p) {
		chunks += 1;
	} else {
		console_printf("t_strdup fail s:%s chunks:%i", c, chunks);
		while (1) {cpu_halt();}
	}
	return p;
}

void t_free (void *ptr) {
	chunks -= 1;
	free(ptr);
}

int t_chunks (void) {
	return chunks;
}

/* ================================ */


void cpu_sleep (void) {
	;
}

void cpu_yield (void) {
	;
}

void cpu_halt (void) {
	console_printf("System halted");
	while(1) {/*CLI*/ cpu_sleep();}
}



