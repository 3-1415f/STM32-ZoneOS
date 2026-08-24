#ifndef __WINDOW_H
#define __WINDOW_H

#include "main.h"
#include "kernel.h"
#include "oled.h"
#include "def.h"

typedef struct window {
  uint16_t x, y, w, h;
  uint8_t flag;
  uint8_t *buf;
  const char *title;
  // icon 7x7
  const uint8_t *icon;
  struct window *z_next;
} window_t;

#define MAX_WINDOWS     10

#define WINDOW_FLAG_RESIZABLE 1
#define WINDOW_FLAG_MINIMIZED 2
#define WINDOW_FLAG_MAXIMIZED 4

#define WINDOW_FLAG_DEFAULT (WINDOW_FLAG_RESIZABLE)

window_t *WindowCreate(uint16_t w, uint16_t h, uint8_t window_flag, const char *title, const uint8_t *icon);

void WindowSetFlag(window_t *win, uint8_t flag);

void WindowDestroy(window_t *win);

void WindowResize(window_t *win, uint16_t w, uint16_t h);

void WindowFocus(window_t *win);

void WindowMaximize(window_t *win);

void WindowMinimize(window_t *win);

void WindowClear(window_t *win);

void WindowRender(window_t *win);

void WindowDrawChar(window_t *win, int16_t x, int16_t y, int8_t w, char ch);

void WindowDrawString(window_t *win, int16_t x, int16_t y, int8_t w, const char *s);

uint8_t WindowRedraw(window_t *win);

extern uint16_t screen_x, screen_y;
extern window_t *window_bottom;
extern const uint8_t DEFAULT_ICON[];
extern window_t windows[MAX_WINDOWS];
extern uint32_t window_mask;
extern window_t *last_maximized_window;

#endif