#include "window.h"
#include <string.h>

#define MT 9
#define MB 1
#define ML 1
#define MR 1

window_t windows[MAX_WINDOWS];
window_t *window_bottom;
uint32_t window_mask = 0;
uint16_t screen_x = 0, screen_y = 0;
window_t *last_maximized_window = 0;

// icon 7x7
const uint8_t DEFAULT_ICON[] = {
  0x7F, 0x45, 0x45, 0x45, 0x45, 0x45, 0x7F
};

const uint8_t icons[] = {
  0x04, 0x08, 0x10, 0x20, 0x10, 0x08, 0x04, 0x00,
  0x10, 0x08, 0x04, 0x02, 0x04, 0x08, 0x10, 0x00,
  0x00, 0x22, 0x14, 0x08, 0x14, 0x22, 0x00
};

window_t *WindowCreate(uint16_t w, uint16_t h, uint8_t window_flag, const char *title, const uint8_t *icon)
{
  uint8_t idx = 0;
  __disable_irq();
  while (idx < MAX_WINDOWS && window_mask & (1 << idx))
    idx++;
  window_mask |= (1 << idx);
  __enable_irq();

  if (idx >= MAX_WINDOWS)
    return 0;

  window_t *win = &windows[idx];
  win->w = w;
  win->h = h;
  win->flag = window_flag;
  win->title = title;
  win->icon = icon;
  win->buf = (uint8_t *)heap_malloc(((w + 31) & ~31) * ((h + 31) & ~31) / 8);
  win->z_next = 0;

  if (window_bottom == 0)
  {
    win->x = screen_x + 16;
    win->y = screen_y + 16;
    window_bottom = win;
    return win;
  }

  window_t *p = window_bottom;
  while (p->z_next)
    p = p->z_next;
  win->x = p->x + 16;
  win->y = p->y + 16;
  p->z_next = win;
  return win;
}

void WindowDestroy(window_t *win)
{
  if (last_maximized_window == win)
  {
    window_t *p = window_bottom;
    window_t *last = 0;
    while (p)
    {
      p = p->z_next;
      if (p->flag & WINDOW_FLAG_MAXIMIZED && !(p->flag & WINDOW_FLAG_MINIMIZED))
        last = p;
    }
    last_maximized_window = last;
  }
  if (win == window_bottom)
    window_bottom = win->z_next;
  else
  {
    window_t *p = window_bottom;
    while (p && p->z_next != win)
      p = p->z_next;
    if (!p)
      return;
    p->z_next = win->z_next;
  }
  heap_free(win->buf);
  window_mask &= ~(1 << (win - windows));
}

void WindowResize(window_t *win, uint16_t w, uint16_t h)
{
  if ((win->h+31)>>5 != (h+31)>>5 || (win->w+31)>>5 != (w+31)>>5)
  {
    heap_free(win->buf);
    win->buf = (uint8_t *)heap_malloc(((w + 31) & ~31) * ((h + 31) & ~31) / 8);
  }
  win->w = w;
  win->h = h;
}

void WindowFocus(window_t *win)
{
  if (win->flag & WINDOW_FLAG_MINIMIZED)
  {
    win->flag &= ~WINDOW_FLAG_MINIMIZED;
    win->z_next = 0;
    if (window_bottom == 0)
    {
      window_bottom = win;
      return;
    }
    window_t *p = window_bottom;
    while (p->z_next)
      p = p->z_next;
    p->z_next = win;
    return;
  }
  window_t *p = window_bottom;
  if (window_bottom == win)
  {
    if (win->z_next == 0) return;
    window_bottom = window_bottom->z_next;
  }
  else
  {
    while (p->z_next != win)
      p = p->z_next;
    p->z_next = win->z_next;
  }
  while (p->z_next)
    p = p->z_next;
  win->z_next = 0;
  p->z_next = win;
}

void WindowMaximize(window_t *win)
{
  if (win->flag & WINDOW_FLAG_MAXIMIZED)
  {
    win->flag &= ~WINDOW_FLAG_MAXIMIZED;
    win->x = screen_x + 16;
    win->y = screen_y + 12;
    WindowResize(win, 100, 50);
    if (last_maximized_window == win)
    {
      window_t *p = window_bottom;
      window_t *last = 0;
      while (p)
      {
        p = p->z_next;
        if (p->flag & WINDOW_FLAG_MAXIMIZED && !(p->flag & WINDOW_FLAG_MINIMIZED))
          last = p;
      }
      last_maximized_window = last;
    }
    return;
  }
  win->flag |= WINDOW_FLAG_MAXIMIZED;
  WindowResize(win, OLED_W - 13, OLED_H - 10);
  WindowFocus(win);
  last_maximized_window = win;
}

void WindowMinimize(window_t *win)
{
  win->flag |= WINDOW_FLAG_MINIMIZED;
  if (last_maximized_window == win)
  {
    window_t *p = window_bottom;
    window_t *last = 0;
    while (p)
    {
      p = p->z_next;
      if (p->flag & WINDOW_FLAG_MAXIMIZED && !(p->flag & WINDOW_FLAG_MINIMIZED))
        last = p;
    }
    last_maximized_window = last;
  }
  if (window_bottom == win)
  {
    window_bottom = 0;
    return;
  }
  window_t *p = window_bottom;
  while (p->z_next != win)
    p = p->z_next;
  p->z_next = win->z_next;
}

void WindowClear(window_t *win)
{
  memset(win->buf, 0, (win->w + 31 & ~31) * (win->h + 31 & ~31) / 8);
}

void WindowRender(window_t *win)
{
  if (win->flag & WINDOW_FLAG_MINIMIZED || !win->buf)
    return;

  uint16_t w = win->w;
  uint16_t h = win->h;

  int16_t src_x, src_y;
  if (win->flag & WINDOW_FLAG_MAXIMIZED)
  {
    src_x = 12;
    src_y = 9;
  }
  else
  {
    src_x = win->x - screen_x;
    src_y = win->y - screen_y;
  }

  if ( w + src_x + MR <= 0 || h + src_y + MB <= 0 || src_x - ML >= OLED_W || src_y - MT >= OLED_H || w == 0 || h == 0)
    return;

  if (src_x > 0)
    OLED_DrawVLine(src_x - 1, MAX(0, src_y - MT), MIN(OLED_H, src_y + h + MB));
  if (src_x + w < OLED_W)
    OLED_DrawVLine(src_x + w, MAX(0, src_y - MT), MIN(OLED_H, src_y + h + MB));
  if (src_y + h < OLED_H)
    OLED_DrawHLine(src_y + h, MAX(0, src_x - ML), MIN(OLED_W, src_x + w + MR));
  if (src_y > 0)
    OLED_FillRect(MAX(0, src_x), MAX(0, src_y - MT), MIN(OLED_W, src_x + w), src_y);
  if (src_y > 1)
  {
    int8_t y = src_y - 8;
    for (uint8_t i = MAX(0, -src_x); i < MIN(7, OLED_W - src_x); i++) {
      uint8_t row = win->icon[i];
      if (y >= 0)
        oled_buf[y >> 3][src_x + i] ^=  row << (y & 7);
      if ((y & 7) > 1 && y <= OLED_H - 7)
        oled_buf[(y >> 3) + 1][src_x + i] ^=  row >> (8 - (y & 7));
    }

    if (win->title)
      OLED_DrawString(src_x + 8, src_y - 8, w - 32, win->title);

    int8_t icon_x = src_x + win->w - 23;
    for (uint8_t i = MAX(0, -icon_x); i < MIN(23, OLED_W - icon_x); i++) {
      uint8_t row = icons[i];
      if (y >= 0)
        oled_buf[y >> 3][icon_x + i] ^=  row << (y & 7);
      if ((y & 7) > 1 && y <= OLED_H - 7)
        oled_buf[(y >> 3) + 1][icon_x + i] ^=  row >> (8 - (y & 7));
    }
  }

  if ( w + src_x <= 0 || h + src_y <= 0 || src_x >= OLED_W || src_y >= OLED_H || w == 0 || h == 0)
    return;

  uint16_t page_size = (w + 31) & ~31;

  if (src_x + w > OLED_W) w = OLED_W - src_x;
  if (src_y + h > OLED_H) h = OLED_H - src_y;

  int16_t p1 = src_y / 8;
  int16_t p2 = (src_y + h - 1) / 8;

  if (p1 == p2)
  {
    uint8_t b = 0xFF >> (-h & 7) << (src_y & 7);
    for (uint16_t x = src_x > 0 ? src_x : 0; x < src_x + w; x++)
      oled_buf[p1][x] = (oled_buf[p1][x] & ~b) | (win->buf[x - src_x] << (src_y & 7) & b);
  }
  else
  {
    if (src_y < 0) p1 = (src_y-7) / 8;

    uint8_t b1 = ~(0xFF << (src_y & 7));
    uint8_t b2 = 0xFF >> (-(src_y + h) & 7);

    for (uint16_t x = src_x > 0 ? 0 : -src_x; x < w; x++)
    {
      if (p1 >= 0) oled_buf[p1][x + src_x] = (oled_buf[p1][x + src_x] & b1) | (win->buf[x] << (src_y & 7));
      if (p2 < OLED_PAGES) oled_buf[p2][x + src_x] = (oled_buf[p2][x + src_x] & ~b2)
      | (b2 & ((uint16_t)win->buf[(p2 - p1 - 1) * page_size + x] | (uint16_t)win->buf[(p2 - p1) * page_size + x] << 8) >> (8 - (src_y & 7)));
    }
    for (int16_t p = p1 > -1 ? p1 + 1 : 0; p < p2; p++)
    {
      uint8_t *dst = &oled_buf[p][src_x];
      uint8_t *src = win->buf + (p - p1) * page_size;

      for (uint16_t x = src_x > 0 ? 0 : -src_x; x < w; x++)
        dst[x] = ((uint16_t)*(src + x - page_size) | (uint16_t)src[x] << 8) >> (8 - (src_y & 7));
    }
  }
}

void WindowDrawChar(window_t *win, int16_t x, int16_t y, int8_t w, char ch)
{
  if (x < -5) return;
  if (y >= OLED_H) return;
  if (ch < ' ' || ch > '~') return;

  const uint16_t page_size = (win->w + 31) & ~31;
  const uint8_t *g = font_data[ch - ' '];
  w = MIN(MIN(5, win->w - x), w);
  for (uint8_t i = MAX(0, -x); i < w; i++) {
    uint8_t row = g[i];
    if (y >= 0)
      win->buf[(y >> 3) * page_size + x + i] ^=  row << (y & 7);
    if ((y & 7) > 1 && y <= win->h - 7)
      win->buf[((y >> 3) + 1) * page_size + x + i] ^=  row >> (8 - (y & 7));
  }
}

void WindowDrawString(window_t *win, int16_t x, int16_t y, int8_t w, const char *s)
{
  while (*s && w > 0) {WindowDrawChar(win, x, y, w, *s); x += 6; w -= 6; s++;}
}

uint8_t WindowRedraw(window_t *win)
{
  return win->x + win->w >= screen_x
      && win->y + win->h >= screen_y
      && win->x <= screen_x + OLED_W
      && win->y <= screen_y + OLED_H
      && last_maximized_window != win
      && last_maximized_window != 0;
}