#ifndef PROCESS_H
#define PROCESS_H

#include <stdint.h>
#include <stdbool.h>
#include "config.h"
#include "task.h"
#include "elfloader.h"

#define PROCESS_FILETYPE_ELF 0
#define PROCESS_FILETYPE_BINARY 1

typedef unsigned char process_file_t;

struct process_allocation
{
    void *ptr;
    size_t size;
};

typedef struct command_arg
{
    char arg[512];
    struct command_arg *next;
} command_arg_t;

typedef struct {
    int argc;
    char **argv;
} process_args_t;

struct process
{
    uint16_t id;
    char filename[MYOS_MAX_PATH];
    struct task *task;
    // malloc allocations of the process
    struct process_allocation allocations[MYOS_MAX_PGM_ALLOCATIONS];
    process_file_t filetype;
    // physical pointer to the process memory
    union {
        void *ptr;
        elf_file *elf_file;
    };
    
    // physical pointer to the stack memory
    void *stack;
    // size of the data pointed to by ptr
    uint32_t size;
    struct keyboard_buffer
    {
        char buffer[MYOS_KEYBOARD_BUFFER_SIZE];
        int head;
        int tail;
    } keyboard;

    process_args_t arguments;
};


int process_switch(struct process *process);
int process_load(const char *filename, struct process **process);
int process_load_for_slot(const char *filename, struct process **process, int process_slot);
int process_load_switch(const char *filename, struct process **process);
struct process *process_get_current();
struct process *process_get(int index);
void process_get_args(struct process *process, int *argc, char **argv[]);
int process_inject_args(struct process *process, command_arg_t *root_arg);
int process_terminate(struct process *process);

void *process_malloc(struct process *process, size_t size);
void process_free(struct process *process, void *ptr);

#endif