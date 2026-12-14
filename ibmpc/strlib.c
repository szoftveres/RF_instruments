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
