#include "window.h"

window_t windows[MAX_WINDOWS];
window_t *window_bottom;

window_t *window_create(uint8_t w, uint8_t h)
{
  uint8_t idx = 0;
  while (idx < MAX_WINDOWS && windows[idx].visible)
    idx++;

  if (idx >= MAX_WINDOWS)
    return 0;

  window_t *win = &windows[idx];
  win->x = 32;
  win->y = 32;
  win->w = w;
  win->h = h;
  win->visible = 1;
  win->buf = heap_malloc(((w + 15) & ~15) * ((h + 15) & ~15) / 8);
  win->z_next = 0;

  if (window_bottom)
    window_bottom->z_next = win;
  window_bottom = win;

  return win;
}

