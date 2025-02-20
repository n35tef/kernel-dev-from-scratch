#ifndef MYOS_H
#define MYOS_H

#include <stddef.h>
#include <stdbool.h>

void print(const char *msg);
int myos_getkey();
int myos_getkey_block();
void myos_putchar(char c);
void *myos_malloc(size_t size);
void myos_free(void *ptr);
void myos_terminal_readline(char *out, int max, bool output_while_typing);
void myos_process_load_start(const char *filename);

#endif