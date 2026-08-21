#include "mem.h"

uint32_t heap_pool[HEAP_BLOCK_NUM][HEAP_BLOCK_SIZE];
uint8_t heap_pool_used[HEAP_BLOCK_NUM] = {0x80 | HEAP_BLOCK_NUM, [HEAP_BLOCK_NUM - 1] = 0x80 | HEAP_BLOCK_NUM};

void *heap_malloc(uint32_t size)
{
  if (size == 0)
    return 0;

  uint32_t blocks = (size - 1) / (HEAP_BLOCK_SIZE * sizeof(uint32_t)) + 1;
  if (blocks > HEAP_BLOCK_NUM)
    return 0;

  __disable_irq();
  uint8_t *p = heap_pool_used;
  while (*p < ((blocks - 1) | 0x80))
  {
    if (p >= heap_pool_used + HEAP_BLOCK_NUM)
    {
      __enable_irq();
      return 0;
    }
    p += (*p&0x7f) + 1;
  }

  if ((*p&0x7f) >= blocks) // (*p&0x7f + 1) > blocks
    p[*p&0x7f] = p[blocks] = *p - blocks; // = (*p&0x7f - blocks) | 0x80
  *p = p[blocks - 1] = blocks - 1;
  __enable_irq();

  return heap_pool[p - heap_pool_used];
}

void heap_free(void *ptr)
{
  if (ptr < (void *)heap_pool || ptr >= (void *)(heap_pool + HEAP_BLOCK_NUM * HEAP_BLOCK_SIZE * sizeof(uint32_t)))
    return;

  uint8_t idx = (uint8_t)(((uint32_t)ptr - (uint32_t)heap_pool) / HEAP_BLOCK_SIZE);
  uint8_t *p = heap_pool_used + idx;
  __disable_irq();
  if (idx > 0 && (*(p-1) & 0x80))
    if (idx+*p+1 < HEAP_BLOCK_NUM && (p[*p+1] & 0x80))
      *(p-1-(*(p-1)&0x7f)) = p[*p+1+(p[*p+1]&0x7f)] = 2 + *p + *(p+*p+1) + (*(p-1) & 0x7f);
    else
      *(p-1-(*(p-1)&0x7f)) = p[*p] = 1 + *p + *(p-1);
  else
    if (idx+*p+1 < HEAP_BLOCK_NUM && (p[*p+1] & 0x80))
      *p = p[*p+1+(p[*p+1]&0x7f)] = 1 + *p + p[*p+1];
    else
      *p = p[*p] = *p | 0x80;
  __enable_irq();
}