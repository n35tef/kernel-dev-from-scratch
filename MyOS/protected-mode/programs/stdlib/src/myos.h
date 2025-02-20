#ifndef MYOS_H
#define MYOS_H

#include <stddef.h>

void print(const char *msg);
int getkey();
void myos_putchar(char c);
void *myos_malloc(size_t size);
void myos_free(void *ptr);

#endif