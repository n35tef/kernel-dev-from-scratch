#include "shell.h"
#include "stdio.h"
#include "stdlib.h"
#include "myos.h"

int main(int argc, char **argv)
{
    print("MyOS v.0.0.1\n");
    while(true) {
        print("> ");
        char buf[1024];
        myos_terminal_readline(buf, sizeof(buf), true);
        print("\n");
        myos_system_run(buf);
        print("\n");
    }
    return 0;
}