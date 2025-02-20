#include "myos.h"

int myos_getkey_block()
{
    int val;
    do {
        val = myos_getkey();
    }
    while (!val);
    return val;
}

void myos_terminal_readline(char *out, int max, bool output_while_typing)
{
    int i = 0;
    for (i = 0; i < max-1; i++) {
        char key = myos_getkey_block();
        if (key == 13)
            break; // carriage return
        if (output_while_typing)
            myos_putchar(key);
        if ((key == 0x08) && (i >= 1)) {
            out[i-1] = 0x00;
            i -= 2;
            continue;
        }
        out[i] = key;
    }
    out[i] = 0x00;

}