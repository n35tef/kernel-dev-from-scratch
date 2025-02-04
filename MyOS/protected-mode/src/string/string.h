#ifndef STRING_H
#define STRING_H

#include <stdbool.h>
#include <stddef.h>

size_t strlen(const char *str);
size_t strnlen(const char * str, int max);
void strcpy(char *dest, const char *src);

bool is_digit(char c);
int to_int_digit(char c);


#endif