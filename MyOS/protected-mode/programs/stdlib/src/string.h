#ifndef MYOS_STRING_H
#define MYOS_STRING_H

#include <stdbool.h>
#include <stddef.h>

size_t strlen(const char *str);
size_t strnlen(const char * str, int max);
void strcpy(char *dest, const char *src);
char *strtok(char *str, const char *delim);

int istrncmp(const char *str1, const char *str2, int n);
int strncmp(const char *str1, const char *str2, int len);
int strnlen_terminator(const char *str, int max, char terminator);
char tolower(char s1);


bool is_digit(char c);
int to_int_digit(char c);


#endif