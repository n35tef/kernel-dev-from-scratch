#include "myos.h"
#include "stdlib.h"
#include "stdio.h"

int main(int argc, char **argv)
{
    print("Hello itoa: ");
    print(itoa(3000));
    putchar('Z');
    printf("printing number %i\n", 23456);
    void *ptr = malloc(512);
    free(ptr);
    if (ptr) ;

    while(1) {
        if (getkey() != 0)
            print("key was pressed\n");
    }
    return 0;
}