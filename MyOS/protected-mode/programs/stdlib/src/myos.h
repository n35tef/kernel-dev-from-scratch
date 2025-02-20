#ifndef MYOS_H
#define MYOS_H

#include <stddef.h>
#include <stdbool.h>

typedef struct command_arg
{
    char arg[512];
    struct command_arg *next;
} command_arg_t;

typedef struct {
    int argc;
    char **argv;
} process_args_t;

void print(const char *msg);
void myos_exit();
int myos_getkey();
int myos_getkey_block();
void myos_putchar(char c);
void *myos_malloc(size_t size);
void myos_free(void *ptr);
void myos_terminal_readline(char *out, int max, bool output_while_typing);
void myos_process_load_start(const char *filename);
void myos_process_get_args(process_args_t *args);
int myos_system(command_arg_t *args);
int myos_system_run(const char *cmd);


command_arg_t *myos_parse_command(const char *command, int max);

#endif