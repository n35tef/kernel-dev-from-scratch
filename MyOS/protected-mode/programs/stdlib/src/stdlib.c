#include "myos.h"
#include "stdlib.h"

void *malloc(size_t size)
{
    return myos_malloc(size);
}

void free(void *ptr)
{
    myos_free(ptr);
}