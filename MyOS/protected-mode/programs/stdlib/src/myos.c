#include "myos.h"
#include "string.h"

command_arg_t *myos_parse_command(const char *command, int max)
{
    command_arg_t *root_command = 0;
    char scommand[1024];
    if (max > (int)sizeof(scommand))
        return 0;
    strcpy(scommand, command);
    char *token = strtok(scommand, " ");
    if(!token)
        goto out;
    root_command = myos_malloc(sizeof(command_arg_t));
    if (!root_command)
        goto out;
    strcpy(root_command->arg, token);
    root_command->next = 0;

    command_arg_t *current = root_command;
    token = strtok(NULL, " ");
    while(token != 0) {
        command_arg_t *new_command = myos_malloc(sizeof(command_arg_t));
        if(!new_command)
            break;
        strcpy(new_command->arg, token);
        new_command->next = 0x00;
        current->next = new_command;
        current = new_command;
        token = strtok(NULL, " ");
    }
out:
    return root_command;
}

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

int myos_system_run(const char *cmd)
{
    char buf[1024];
    strcpy(buf, cmd);
    // root command argument
    command_arg_t *rca = myos_parse_command(buf, sizeof(buf));
    if(!rca)
        return -1;
    return myos_system(rca);
}