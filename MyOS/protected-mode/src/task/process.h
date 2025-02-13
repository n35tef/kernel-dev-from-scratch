#ifndef PROCESS_H
#define PROCESS_H

#include <stdint.h>
#include "config.h"
#include "task.h"

struct process
{
    uint16_t id;
    char filename[MYOS_MAX_PATH];
    struct task *task;
    // malloc allocations of the process
    void *allocations[MYOS_MAX_PGM_ALLOCATIONS];
    // physical pointer to the process memory
    void *ptr;
    // physical pointer to the stack memory
    void *stack;
    // size of the data pointed to by ptr
    uint32_t size;
};

int process_load(const char *filename, struct process **process);

#endif