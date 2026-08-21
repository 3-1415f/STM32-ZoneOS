#ifndef __MEM_H
#define __MEM_H

#include "main.h"

#define HEAP_BLOCK_SIZE 32
#define HEAP_BLOCK_NUM  64

void *heap_malloc(uint32_t size);
void heap_free(void *ptr);

extern uint32_t heap_pool[HEAP_BLOCK_NUM][HEAP_BLOCK_SIZE];
extern uint8_t heap_pool_used[HEAP_BLOCK_NUM];

#endif
