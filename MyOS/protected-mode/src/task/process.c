#include "process.h"
#include "config.h"
#include "memory.h"
#include "status.h"
#include "task.h"
#include "kheap.h"
#include "file.h"
#include "paging.h"
#include "myos_string.h"
#include "elfloader.h"
#include "kernel.h"

struct process *current_process = 0;

static struct process *processes[MYOS_MAX_PROCESSES] = {};
int process_free_process(struct process* process);

static void process_init(struct process *process)
{
    memset(process, 0, sizeof(struct process));
}

struct process *process_get_current()
{
    return current_process;
}

struct process *process_get(int index)
{
    if (index < 0 || index >= MYOS_MAX_PROCESSES)
        return NULL;
    return processes[index];
}

int process_switch(struct process *process)
{
    current_process = process;
    return 0;
}

static int process_find_free_allocation_index(struct process *process)
{
    for (int i = 0; i < MYOS_MAX_PGM_ALLOCATIONS; i++) {
        if (process->allocations[i].ptr == 0)
            return i;
    }

    return -ENOMEM;
}

void *process_malloc(struct process *process, size_t size)
{
    void *ptr = kzalloc(size);
    if (!ptr)
        goto err;
    
    int index = process_find_free_allocation_index(process);
    if (index < 0)
        goto err;
    int res = paging_map_to(process->task->page_directory, ptr, ptr, \
            paging_align_address(ptr+size),\
            PAGING_IS_WRITABLE | PAGING_IS_PRESENT | PAGING_ACCESS_FROM_ALL);
    process->allocations[index].ptr = ptr;
    process->allocations[index].size = size;
    if (res < 0)
        goto err;
    return ptr;
err:
    if(ptr)
        kfree(ptr);
    return 0;
}

static int process_terminate_allocations(struct process *process)
{
    for (int i = 0; i < MYOS_MAX_PGM_ALLOCATIONS; ++i) {
        if (process->allocations[i].ptr)
            process_free(process, process->allocations[i].ptr);
    }
    return 0;
}

int process_free_pgm_data(struct process *process)
{
    switch(process->filetype) {
        case PROCESS_FILETYPE_BINARY:
            if (process->ptr)
                kfree(process->ptr);
            break;
        case PROCESS_FILETYPE_ELF:
            elf_close(process->elf_file);
            break;
        default:
            return -EINVARG;
            break;
    }
    return 0;
}

static void process_switch_to_any()
{
    for (int i=0; i<MYOS_MAX_PROCESSES; ++i) {
        if (processes[i]) {
            process_switch(processes[i]);
            return;
        }
    }
    panic("No process to switch to\n");
}

static void process_unlink(struct process *process)
{
    processes[process->id] = 0x00;
    if (current_process == process)
        process_switch_to_any();
}

int process_free_process(struct process* process)
{
    int res = 0;
    process_terminate_allocations(process);
    process_free_pgm_data(process);

    // Free the process stack memory.
    if (process->stack)
    {    
        kfree(process->stack);
        process->stack = NULL;
    }
    // Free the task
    if (process->task)
    {
        task_free(process->task);
        process->task = NULL;
    }

    kfree(process);

out:
    return res;
}

int process_terminate(struct process* process)
{
    // Unlink the process from the process array.
    process_unlink(process);
    int res = process_free_process(process);
    if (res < 0)
    {
        goto out;
    }
out:
    return res;
}

void process_get_args(struct process *process, int *argc, char **argv[])
{
    *argc = process->arguments.argc;
    *argv = process->arguments.argv;
}

int process_count_command_args(command_arg_t *ra)
{
    command_arg_t *curr = ra;
    int i = 0;
    while(curr) {
        curr = curr->next;
        ++i;
    }
    return i;
}

int process_inject_args(struct process *process, command_arg_t *root_arg)
{
    int res = 0;
    command_arg_t *current = root_arg;
    int i = 0;
    int argc = process_count_command_args(root_arg);
    if (argc == 0)
        return -EIO;
    char **argv = process_malloc(process, sizeof(const char *) * argc);
    if (!argv)
        return -ENOMEM;
    while(current) {
        char *arg_str = process_malloc(process, sizeof(current->arg));
        if (!arg_str)
            return -ENOMEM;
        strcpy(arg_str, current->arg);
        argv[i] = arg_str;
        current = current->next;
        i++;
    }
    process->arguments.argc = argc;
    process->arguments.argv = argv;

    return res;
}
void process_free(struct process *process, void *ptr)
{
    int i = 0;
    do {
        if (process->allocations[i].ptr == ptr) {
            break;
        }
    } while (++i < MYOS_MAX_PGM_ALLOCATIONS);
    // allocation ptr from different process, skip
    if (i == MYOS_MAX_PGM_ALLOCATIONS)
        return;

    struct process_allocation *alloc = &process->allocations[i];
    int res = paging_map_to(process->task->page_directory, alloc->ptr, alloc->ptr, \
    paging_align_address(alloc->ptr+alloc->size), 0x00);
    if (res < 0)
        return;
    alloc->ptr = 0;
    alloc->size = 0;

    kfree(ptr);
    
}

static int process_load_binary(const char *filename, struct process *process)
{
    int res = 0;

    int fd = fopen(filename, "r");
    if (!fd) {
        res = -EIO;
        goto err;
    }

    struct file_stat stat;
    res = fstat(fd, &stat);
    if (res != MYOS_ALL_OK) {
        res = -EIO;
        goto err;
    }

    void *program_data_ptr = kzalloc(stat.filesize);
    if (!program_data_ptr) {
        res = -ENOMEM;
        goto err;
    }

    if (fread(program_data_ptr, stat.filesize, 1, fd) != 1) {
        kfree(program_data_ptr);
        res = -EIO;
        goto err;
    }

    process->filetype = PROCESS_FILETYPE_BINARY;
    process->ptr = program_data_ptr;
    process->size = stat.filesize;
    
err:
    fclose(fd);
    return res;
}

static int process_load_elf(const char *filename, struct process *process)
{
    int res = 0;
    elf_file *ef = 0;
    res = elf_load(filename, &ef);
    if (res < 0)
        goto err;
    
    process->filetype = PROCESS_FILETYPE_ELF;
    process->elf_file = ef;
    return res;
err:
    res = -EINFORMAT;
    return res;
}

static int process_load_data(const char *filename, struct process *process)
{
    int res = 0;
    res = process_load_elf(filename, process);
    if (res == -EINFORMAT)
        res = process_load_binary(filename, process);
    return res;
}

int process_map_binary(struct process *process)
{
    int res = 0;
    struct paging_4gb_chunk *de = process->task->page_directory;
    paging_map_to(de, (void *)MYOS_PGM_VIRT_ADDR, process->ptr, \
            paging_align_address(process->ptr + process->size), \
            PAGING_IS_PRESENT | PAGING_ACCESS_FROM_ALL | PAGING_IS_WRITABLE);

    return res;
}

int process_map_elf(struct process *process)
{
    int res = 0;
    elf_file *ef = process->elf_file;
    elf_header *eh = elf_header_get(ef);
    elf32_phdr *phdrs = elf_pheader(eh);
    for (int i = 0; i < eh->e_phnum; i++) {
        elf32_phdr *phdr = &phdrs[i];
        int flags = PAGING_IS_PRESENT | PAGING_ACCESS_FROM_ALL;
        void *phdr_phys_address = elf_phdr_phys_address(ef, phdr);
        if (phdr->p_flags & PF_W) {
            flags |= PAGING_IS_WRITABLE;
        }
        
        res = paging_map_to(process->task->page_directory, \
                paging_align_to_lower_page((void *)phdr->p_vaddr),\
                paging_align_to_lower_page(phdr_phys_address),\
                paging_align_address(phdr_phys_address+phdr->p_memsz), flags);
    }
    return res;
}

// process must be loaded before call to this function
int process_map_memory(struct process *process)
{
    int res = 0;
    if (process->filetype == PROCESS_FILETYPE_BINARY) {
        res = process_map_binary(process);
        if (res < 0)
            goto out;
    }
    else if (process->filetype == PROCESS_FILETYPE_ELF) {
        res = process_map_elf(process);
        if (res < 0)
            goto out;
    }
    else {
        panic("process_map_memory(): unknown process filetype\n");
    }
    paging_map_to(process->task->page_directory, \
                (void *)MYOS_PROGRAM_VIRT_STACK_ADDR_END, \
                process->stack, paging_align_address(\
                process->stack+MYOS_USER_PROGRAM_STACK_SIZE), \
                PAGING_IS_PRESENT | PAGING_ACCESS_FROM_ALL | PAGING_IS_WRITABLE);

out:
    return res;
}

int process_get_free_slot()
{
    for (int i = 0; i< MYOS_MAX_PROCESSES; i++) {
        if (processes[i] == 0)
            return i;
    }
    return -EISTKN;
}

int process_load_for_slot(const char *filename, struct process **process, int process_slot)
{
    int res = 0;
    struct process *p;
    if (process_get(process_slot) != 0)
        return -EISTKN;

    p = kzalloc(sizeof(struct process));
    if (!p)
        return -ENOMEM;
    
    process_init(p);
    res = process_load_data(filename, p);
    if (res < 0) {
        res = -EIO;
        goto err;
    }

    p->stack = kzalloc(MYOS_USER_PROGRAM_STACK_SIZE);
    if (!p->stack) {
        res = -ENOMEM;
        goto err;
    }
    strcpy(p->filename, filename);
    p->id = process_slot;

    // create a task
    p->task = task_new(p);
    if (p->task == NULL)
        goto err;
    res = process_map_memory(p);
    if (res < 0)
        goto err;
    *process = p;

    // Add the process to the array
    processes[process_slot] = p;

err:
    if (res != MYOS_ALL_OK) {
        if(p && p->task) {
            task_free(p->task);
            process_free_process(p);
            p = NULL;
            *process = NULL;
            res = -EIO;
        }
    }
    return res;
}

int process_load(const char *filename, struct process **process)
{
    int res = 0;
    int process_slot = process_get_free_slot();
    if (process_slot < 0) {
        res = -EISTKN;
        goto err;
    }
    res = process_load_for_slot(filename, process, process_slot);
err:
    return res;
}

int process_load_switch(const char *filename, struct process **process)
{
    int res = process_load(filename, process);
    if (res == MYOS_ALL_OK)
        process_switch(*process);
    return res;
}