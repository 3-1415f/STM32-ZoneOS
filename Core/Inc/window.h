#ifndef __WINDOW_H
#define __WINDOW_H

#include "main.h"
#include "mem.h"
#include "oled.h"
#include "def.h"

typedef struct window {
  uint16_t x, y, w, h;
  uint8_t flag, *buf;
  const char *title;
  struct window *z_next;
} window_t;

#define MAX_WINDOWS     10

#define WINDOW_FLAG_VISIBLE 1
#define WINDOW_FLAG_RESIZABLE 2
#define WINDOW_FLAG_MAXIMIZED 4

window_t *window_create(uint16_t w, uint16_t h, const char *title);

void window_destroy(window_t *win);

void window_resize(window_t *win, uint16_t w, uint16_t h);

void window_focus(window_t *win);

void window_render(window_t *win);

// uint8_t window_redraw(window_t *win);

extern uint16_t screen_x, screen_y;
extern window_t *window_bottom;

#endif