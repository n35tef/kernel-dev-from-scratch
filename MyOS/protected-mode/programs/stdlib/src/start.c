#include "myos.h"

extern int main(int argc, char **argv);
void c_start()
{
    process_args_t args;
    myos_process_get_args(&args);

    int res = main(args.argc, args.argv);
    if (res == 0) {
        
    }
}