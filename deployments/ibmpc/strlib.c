#include "strlib.h"
#include "malloc.h" // strdup

size_t strlen (const char* s) {
    size_t  ret;
    for (ret = 0; *s; ++s, ++ret);
    return ret;
}

void* memcpy (void* d, const void* s, size_t len) {
    for (;len; --len, ++d, ++s) {
        *(char*)d = *(char*)s;
    }
    return d;
}

char* strcpy (char *d, const char* s) {
    while ((*d++ = *s++));
    return d;
}


char* strncpy (char *d, const char* s, int n) {
    while (n && (*d++ = *s++)) {
        n--;
    }
    return d;
}


char* strdup (const char *s) {
    int size = strlen(s) + 1;
    char* d = (char*)malloc(size);
    strcpy(d, s);
    return d;
}


char* strcat (char *d, const char* s) {
    while (*d) {d++;};
    while ((*d++ = *s++));
    return d;
}

int strcmp (const char *s1, const char* s2) {
    while (1) {
        if (*s1 != *s2) {
            return 1;
        }
        if (!(*s1)) {
            break;
        }
        s1 += 1;
        s2 += 1;
    }
    return 0;
}

void *memset (void *s, int c, size_t n) {
    char* it = (char*)s;
    while (n--) {
        *it = (char)c;
        it++;
    }
    return s;
}



static int
_putu (unsigned int num, int digits, char** bufp) {
    int n = 1;
    if (num / 10){
        n += _putu(num / 10, digits ? (digits - 1) : 0, bufp);
    } else {
        while (digits) {
            **bufp = ' ';
            *bufp += 1;
            --digits;
            ++n;
        }
    }
    **bufp = ((num % 10) + '0');
    *bufp += 1;
    return n;
}

static int
_putx (unsigned int num, int digits, char** bufp) {
    int n = 1;
    if (num / 0x10) {
        n += _putx(num / 0x10, digits ? (digits - 1) : 0, bufp);
    } else {
        while (digits) {
            **bufp = '0';
            *bufp += 1;
            --digits;
            ++n;
        }
    }
    **bufp = ((num % 0x10) + (((num % 0x10) > 9) ? ('a' - 10) : ('0')));
    *bufp += 1;
    return n;
}


int vsprintf (char *buf, const char *fmt, va_list ap) {
    int c = 0;
    int digits = 0;
    for (;*fmt; fmt++) {
        if (*fmt != '%') {
            *buf = *fmt;
            buf += 1;
            c++;
            continue;
        }
        fmt++;
        while ((*fmt >= '0') && (*fmt <= '9')) {
            digits *= 10;
            digits += (*fmt - '0');
            fmt++;
        }
        switch (*fmt) {
          case 'c':
            *buf = (char)va_arg(ap, unsigned int);
            buf += 1;
            c++;
            break;
          case 's': {
                char* s = va_arg(ap, char*);
                while (*s) {
                    *buf = *s++;
                    buf += 1;
                    c++;
                }
            }
            break;
          case 'x':
          case 'X':
            c += _putx(va_arg(ap, unsigned int), digits ? (digits - 1) : 0, &buf);
            digits = 0;
            break;
          case 'd':
          case 'i':
          case 'u':
            c += _putu(va_arg(ap, unsigned int), digits ? (digits - 1) : 0, &buf);
            digits = 0;
            break;
        }
    }
    *buf = '\0';
    return c;
}


int sprintf (char* buf, const char* fmt, ...) {
    int c;
    va_list ap;
    va_start(ap, fmt);
    c = vsprintf(buf, fmt, ap);
    va_end(ap);
    return c;
}


