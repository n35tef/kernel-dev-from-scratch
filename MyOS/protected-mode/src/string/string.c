#include "string.h"

size_t strlen(const char * str)
{
  size_t len = 0;
  while (str[len]) {
    ++len;
  }
  return len;
}

size_t strnlen(const char * str, int max)
{
    size_t i;
    for (i = 0; i < max; i++) {
        if(str[i] == 0)
            break;
    }
    return i;
}

bool is_digit(char c)
{
    return ((c >= 48) && (c <= 57));
}

int to_int_digit(char c)
{
    return c - '0';
}

void strcpy(char *dest, const char *src)
{
    while (*src != 0) {
      *dest++ = *src++;
    }
    
    *dest = 0;
}