#ifndef __WINDOW_H
#define __WINDOW_H

#include "main.h"
#include "mem.h"

typedef struct window {
  uint8_t x, y, w, h, visible, *buf;
  struct window *z_next;
} window_t;

#define MAX_WINDOWS     10

window_t *window_create(uint8_t w, uint8_t h);

#endif
