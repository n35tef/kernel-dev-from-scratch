#include "myos.h"
#include "stdlib.h"

char *itoa(int i)
{
    static char text[12];
    int loc = 11;
    text[11] = 0;
    char neg = 0;
    if (i < 0) {
        neg = 1;
        i = -i;
    }
        
    while(i) {
        text[--loc] = (i % 10) + '0';
        i /= 10;
    }
    if (loc == 11)
        text[--loc] = '0';
    if (neg)
        text[--loc] = '-';
    return &text[loc];
}

void *malloc(size_t size)
{
    return myos_malloc(size);
}

void free(void *ptr)
{
    myos_free(ptr);
}