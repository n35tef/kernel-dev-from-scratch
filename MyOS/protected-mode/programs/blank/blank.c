#include "myos.h"
#include "stdlib.h"
#include "stdio.h"

int main(int argc, char **argv)
{
    print("Hello itoa: ");
    print(itoa(3000));
    putchar('Z');
    printf("\nprinting number %i\n", 23456);
    void *ptr = malloc(512);
    free(ptr);
    
    char buf[1024];
    myos_terminal_readline(buf, sizeof(buf), true);
    print(buf);

    //myos_getkey_block();
    print("key was pressed\n");
    while(1) {
            
    }
    return 0;
}