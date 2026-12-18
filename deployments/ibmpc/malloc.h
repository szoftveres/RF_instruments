#ifndef _MALLOC_H_
#define _MALLOC_H_

#include <stddef.h>

void* malloc (size_t len);
void free (void *p);

int heap_free_bytes (void);

#endif


