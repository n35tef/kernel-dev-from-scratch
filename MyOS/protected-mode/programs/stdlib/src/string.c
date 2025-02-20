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

int strnlen_terminator(const char *str, int max, char terminator)
{
    int i;
    for (i = 0; i < max; i++) {
      if (str[i] == '\0' || str[i] == terminator)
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

char tolower(char s1)
{
  if (s1 >= 65 && s1 <= 90)
    s1 += 32;
  return s1;
}
int istrncmp(const char *s1, const char *s2, int n)
{
  unsigned char u1, u2;
  while (n-- > 0) {
    u1 = (unsigned char)*s1++;
    u2 = (unsigned char)*s2++;
    if (u1 != u2 && tolower(u1) != tolower(u2))
      return u1 - u2;
    if (u1 == '\0')
      return 0;
  }
  return n;
}

int strncmp(const char *str1, const char *str2, int len)
{
    int i=0; 
    while(i<len) {
      if (str1[i] != str2[i])
        break;
      i++;
    }
    return i - len;
}

char *sp = NULL;
char *strtok(char *str, const char *delimiters)
{
    int i =0;
    int len = strlen(delimiters);
    if (!str && !sp)
        return NULL;
    if (str && !sp)
        sp = str;
    char *p_start = sp;
    while(1) {
        for (i = 0; i<len; i++) {
            if (*p_start == delimiters[i]) {
                ++p_start;
                break;
            }
        }
        if (i == len) {
            sp = p_start;
            break;
        }
    }
    if (*sp == '\0') {
        sp = 0;
        return sp;
    }
    while(*sp != '\0') {
        for (i = 0; i< len; i++) {
            if (*sp == delimiters[i]) {
                *sp = '\0';
                break;
            }
        }
        ++sp;
        if(i < len)
            break;
    }
    return p_start;
}