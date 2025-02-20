#include "task.h"
#include "kernel.h"
#include "status.h"
#include "memory.h"
#include "kheap.h"
#include "process.h"
#include "idt.h"
#include "myos_string.h"

// Current running task
struct task *current_task = 0;

// Task list
struct task *head = 0;
struct task *tail = 0;

struct task *task_get_current()
{
    return current_task;
}

struct task *task_get_next()
{
    if (!current_task->next)
        return head;
    return current_task->next;
}

void task_next()
{
    struct task *next = task_get_next();
    if (!next)
        panic("No more tasks");
    task_switch(next);
    task_return(&next->registers);
}

static void task_list_remove(struct task *task)
{
    if (task->prev)
        task->prev->next = task->next;
    if (task == head)
        head = task->next;
    if (task == tail)
        tail = task->prev;
    if (task == current_task)
        current_task = task_get_next();
}

void task_free(struct task *task)
{
    paging_free_4gb(task->page_directory);
    task_list_remove(task);
    kfree(task);
}

int task_switch(struct task *task)
{
    current_task = task;
    paging_switch(task->page_directory);
    return 0;
}

int task_save_state(struct task *task, struct interrupt_frame *frame)
{
    task->registers.ip = frame->ip;
    task->registers.cs = frame->cs;
    task->registers.ss = frame->ss;
    task->registers.flags = frame->flags;
    task->registers.esp = frame->esp;
    task->registers.ebp = frame->ebp;
    task->registers.eax = frame->eax;
    task->registers.ebx = frame->ebx;
    task->registers.ecx = frame->ecx;
    task->registers.edx = frame->edx;
    task->registers.edi = frame->edi;
    task->registers.esi = frame->esi;

    return 0;
}

int copy_string_from_task(struct task *task, void *virt, void *phys, int max)
{
    if (max >= PAGING_PAGE_SIZE)
        return -EINVARG;
    int res = 0;
    char *tmp = kzalloc(max);
    if(!tmp) {
        res = -ENOMEM;
        goto err;
    }
    uint32_t *task_dir = task->page_directory->directory_entry;
    uint32_t old_entry = paging_get(task_dir, tmp);
    paging_map(task->page_directory, tmp, tmp, PAGING_IS_WRITABLE | PAGING_IS_PRESENT | \
            PAGING_ACCESS_FROM_ALL);
    paging_switch(task->page_directory);
    strcpy(tmp, virt);
    kernel_page();

    res = paging_set(task_dir, tmp, old_entry);
    if (res < 0) {
        res = -EIO;
        goto err2;
    }
    strcpy(phys, tmp);

err2:
    kfree(tmp);
err:
    return res;
}

void task_current_save_state(struct interrupt_frame *frame)
{
    if (!task_get_current())
        panic("No current task to save\n");
    struct task *task = task_get_current();
    task_save_state(task, frame);
}

int task_page()
{
    user_registers();
    task_switch(current_task);
    return 0;
}

int task_page_task(struct task *task)
{
    user_registers();
    paging_switch(task->page_directory);
    return 0;
}

void task_run_first_ever_task()
{
    if (!current_task)
        panic("task_run_first_ever_task(): No current task exists!\n");
    task_switch(head);
    task_return(&head->registers);
}

int task_init(struct task *task, struct process *process)
{
    memset(task, 0, sizeof(struct task));
    // map entire 4gb address space
    task->page_directory = paging_new_4gb(PAGING_IS_PRESENT | PAGING_ACCESS_FROM_ALL);
    if (!task->page_directory)
        return -EIO;
    
    if (process->filetype == PROCESS_FILETYPE_ELF) {
        task->registers.ip = elf_header_get(process->elf_file)->e_entry;
    }
    else {
        task->registers.ip = MYOS_PGM_VIRT_ADDR;
    }
    task->registers.ss = USER_DATA_SEGMENT;
    task->registers.cs = USER_CODE_SEGMENT;
    task->registers.esp = MYOS_PROGRAM_VIRT_STACK_ADDR_START;

    task->process = process;

    return 0;
}

struct task *task_new(struct process *process)
{
    int res = 0;
    struct task *task = kzalloc(sizeof(struct task));
    if (!task)
        return NULL;
    res = task_init(task, process);
    if (res != MYOS_ALL_OK) {
        task_free(task);
        return NULL;
    }
    if (head == 0) {
        head = task;
        tail = task;
        current_task = task;
    }
    else {
        tail->next = task;
        task->prev = tail;
        tail = task;
    }
    return task;
}

void *task_get_stack_item(struct task *task, int index)
{
    void *result = 0;
    uint32_t *sp_ptr = (uint32_t *)task->registers.esp;
    
    task_page_task(task);

    result = (void *)sp_ptr[index];

    kernel_page();
    return result;
}

void *task_virt_to_phys_addr(struct task *task, void *virt)
{
    return paging_get_phys_addr(task->page_directory->directory_entry, virt);
}