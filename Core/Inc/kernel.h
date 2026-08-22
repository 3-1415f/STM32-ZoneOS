#ifndef __KERNEL_H
#define __KERNEL_H

#include "main.h"
#include "window.h"
#include "oled.h"

#define HEAP_BLOCK_SIZE 32
#define HEAP_BLOCK_NUM  64

void *heap_malloc(uint32_t size);
void heap_free(void *ptr);

extern uint32_t heap_pool[HEAP_BLOCK_NUM][HEAP_BLOCK_SIZE];
extern uint8_t heap_pool_used[HEAP_BLOCK_NUM];

typedef struct task_tcb {
  uint32_t *sp;
  void (*task_func)(void);
  struct task_tcb *next;
} task_tcb_t;

#define TASK_STACK_SIZE 128
#define TIME_SLICE      50
#define MAX_TASKS       16

static inline void next_task()
{
  SysTick->VAL = SysTick->LOAD;
  SCB->ICSR = SCB_ICSR_PENDSVSET_Msk;
}

void Key_Read(void);
void task_exit(void);
void task_stack_init(task_tcb_t *tcb, void (*func)(void), uint32_t *stack);
task_tcb_t *new_task(void (*func)(void));
void task_switch(void);
void SysTick_Handler(void);
void system_task(void);
void OsInit(void);
void OsStart(void);

extern volatile uint16_t key_state;
extern uint32_t task_pool_stack[MAX_TASKS][TASK_STACK_SIZE];
extern task_tcb_t task_pool_tcb[MAX_TASKS];
extern task_tcb_t *current_task;
extern uint16_t cursor_x, cursor_y;

#endif