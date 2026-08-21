#include "window.h"
#include <string.h>

window_t windows[MAX_WINDOWS];
window_t *window_bottom;
uint32_t window_mask = 0;
uint16_t screen_x = 0, screen_y = 0;
uint8_t has_maximized_window = 0;

#define MT 10
#define MB 1
#define ML 1
#define MR 1

window_t *window_create(uint16_t w, uint16_t h, const char *title)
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
  win->x = screen_x + 32;
  win->y = screen_y + 32;
  win->w = w;
  win->h = h;
  win->flag = WINDOW_FLAG_VISIBLE;
  win->buf = (uint8_t *)heap_malloc(((w + 31) & ~31) * ((h + 31) & ~31) / 8);
  win->z_next = 0;
  win->title = title;

  if (window_bottom == 0)
  {
    window_bottom = win;
    return win;
  }
  window_t *p = window_bottom;
  while (p)
    p = p->z_next;
  p->z_next = win;
  return win;
}

void window_destroy(window_t *win)
{
  if (window_bottom == win)
    window_bottom = window_bottom->z_next;
  window_mask &= ~(1 << (win - windows));
  heap_free(win->buf);
}

void window_resize(window_t *win, uint16_t w, uint16_t h)
{
  if (win->h>>4 != h>>4 || win->w>>4 != w>>4)
  {
    heap_free(win->buf);
    win->buf = (uint8_t *)heap_malloc(((w + 31) & ~31) * ((h + 31) & ~31) / 8);
  }
  win->w = w;
  win->h = h;
}

void window_focus(window_t *win)
{
  window_t *p = window_bottom;
  while (p)
    p = p->z_next;
  p->z_next = win;
  win->z_next = 0;
  if (window_bottom == win)
    window_bottom = window_bottom->z_next;
}

void window_clear(window_t *win)
{
  memset(win->buf, 0, (win->w + 31 & ~31) * (win->h + 31 & ~31) / 8);
}

void window_render(window_t *win)
{
  if (!(win->flag & WINDOW_FLAG_VISIBLE) || !win->buf)
    return;

  uint16_t w = win->w;
  uint16_t h = win->h;

  int16_t src_x = win->x - screen_x;
  int16_t src_y = win->y - screen_y;

  if ( w + src_x + MR <= 0 || h + src_y + MB <= 0 || src_x - ML >= OLED_W || src_y - MT >= OLED_H || w == 0 || h == 0)
    return;

  if (src_x > 0)
    OLED_DrawVLine(src_x - 1, MAX(0, src_y - MT), MIN(OLED_H, src_y + h + MB));
  if (src_x + w < OLED_W)
    OLED_DrawVLine(src_x + w, MAX(0, src_y - MT), MIN(OLED_H, src_y + h + MB));
  if (src_y - MT >= 0)
    OLED_DrawHLine(src_y - MT, MAX(0, src_x - ML), MIN(OLED_W, src_x + w + MR));
  if (src_y + h < OLED_H)
    OLED_DrawHLine(src_y + h, MAX(0, src_x - ML), MIN(OLED_W, src_x + w + MR));

  if (win->title && src_y - 1 > 0)
    OLED_DrawString(src_x + 1, src_y - 8, w - 2, win->title);

  if ( w + src_x <= 0 || h + src_y <= 0 || src_x >= OLED_W || src_y >= OLED_H || w == 0 || h == 0)
    return;

  uint16_t page_size = (w + 31) & ~31;

  if (src_x + w > OLED_W) w = OLED_W - src_x;
  if (src_y + h > OLED_H) h = OLED_H - src_y;

  int16_t p1 = src_y / 8;
  int16_t p2 = (src_y + h - 1) / 8;
  
  if (p1 == p2)
  {
    uint8_t p = 0xFF >> (8 - (h & 7)) << (src_y & 7);
    for (uint16_t x = src_x > 0 ? src_x : 0; x < src_x + w; x++)
      oled_buf[p1][x] = (oled_buf[p1][x] & ~p) | (win->buf[x - src_x] << (src_y & 7) & p);
  }
  else
  {
    if (src_y < 0) p1 = -1;

    uint8_t b1 = ~(0xFF << (src_y & 7));
    uint8_t b2 = 0xFF >> (-(src_y + h) & 7);
    for (uint16_t x = src_x > 0 ? src_x : 0; x < src_x + w; x++) {
      if (p1 >= 0) oled_buf[p1][x] = (oled_buf[p1][x] & b1) | (win->buf[x - src_x] << (src_y & 7));
      if (p2 < OLED_PAGES) oled_buf[p2][x] = (oled_buf[p2][x] & ~b2) | ((win->buf[(p2 - p1 - 1) * page_size + x - src_x] << (8 - (src_y & 7)) | win->buf[(p2 - p1) * page_size + x - src_x] >> (src_y & 7)) & b2);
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

/*
void window_bufcopy(window_t *win) {
    if (!(win->flag & WINDOW_FLAG_VISIBLE) || !win->buf)
        return;

    int16_t w = win->w;
    int16_t h = win->h;
    if (w == 0 || h == 0) return;

    int16_t src_x = win->x - screen_x;
    int16_t src_y = win->y - screen_y;

    // 2. 正确的 X 轴边界裁剪
    int16_t src_offset_x = 0; // 源缓冲区X偏移
    if (src_x < 0) {
        src_offset_x = -src_x;
        w += src_x;    // 宽度减去超出左边的部分
        src_x = 0;
    }
    if (src_x + w > OLED_W) {
        w = OLED_W - src_x;
    }
    if (w <= 0) return;

    // 3. 正确的 Y 轴边界裁剪
    int16_t src_offset_y = 0; // 源缓冲区Y偏移
    if (src_y < 0) {
        src_offset_y = -src_y;
        h += src_y;    // 高度减去超出上边的部分
        src_y = 0;
    }
    if (src_y + h > OLED_H) {
        h = OLED_H - src_y;
    }
    if (h <= 0) return;

    // 源缓冲区每页的字节对齐大小
    uint16_t page_size = (win->w + 31) & ~31; // 注意: 必须使用原始 win->w 计算

    uint8_t p1 = src_y >> 3;
    uint8_t p2 = (src_y + h - 1) >> 3;

    // 根据源偏移计算源页和源页内偏移位
    uint8_t src_p1_offset = src_offset_y >> 3;
    uint8_t src_p1_shift = src_offset_y & 7;
    uint8_t dst_shift = src_y & 7;

    if (p1 == p2) {
        // 单页处理
        // 修复: 防止 8-(h&7) == 8 时溢出
        uint8_t mask = (0xFF << ((8 - (h & 7)) & 7)) >> dst_shift;

        for (uint16_t x = 0; x < w; x++) {
            // 获取源数据并移位
            uint8_t src_data = win->buf[src_p1_offset * page_size + src_offset_x + x];
            if (src_p1_shift != dst_shift) {
                // 如果源和目标在同一页内，但起始位不同(当窗口部分进入屏幕上方时发生)
                // 此时需要将源数据按目标位置重新对齐
                if (src_p1_shift > dst_shift) {
                    src_data = src_data << (src_p1_shift - dst_shift);
                } else {
                    src_data = src_data >> (dst_shift - src_p1_shift);
                }
            }
            oled_buf[p1][src_x + x] = (oled_buf[p1][src_x + x] & ~mask) | (src_data & mask);
        }
    } else {
        // 跨页处理
        uint8_t b1 = ~(0xFF << dst_shift); // 屏幕上方不需要改写的位
        uint8_t b2 = 0xFF >> ((8 - ((src_y + h) & 7)) & 7); // 屏幕下方不需要改写的位

        // 处理第一页 (p1)
        for (uint16_t x = 0; x < w; x++) {
            uint8_t src1 = win->buf[src_p1_offset * page_size + src_offset_x + x];
            oled_buf[p1][src_x + x] = (oled_buf[p1][src_x + x] & b1) | (src1 << dst_shift);
        }

        // 处理最后一页 (p2)
        uint8_t src_p2_offset = src_p1_offset + (p2 - p1);
        for (uint16_t x = 0; x < w; x++) {
            uint8_t src_prev = win->buf[(src_p2_offset - 1) * page_size + src_offset_x + x];
            uint8_t src_curr = win->buf[src_p2_offset * page_size + src_offset_x + x];
            uint8_t mixed = (src_prev << (8 - dst_shift)) | (src_curr >> dst_shift);
            oled_buf[p2][src_x + x] = (oled_buf[p2][src_x + x] & ~b2) | (mixed & b2);
        }

        // 处理中间完整的页
        for (uint16_t p = p1 + 1; p < p2; p++) {
            uint8_t *dst = &oled_buf[p][src_x];
            uint8_t curr_offset = src_p1_offset + (p - p1);
            uint8_t *src_curr = &win->buf[curr_offset * page_size + src_offset_x];
            uint8_t *src_prev = src_curr - page_size;

            for (uint16_t x = 0; x < w; x++) {
                dst[x] = (src_prev[x] << (8 - dst_shift)) | (src_curr[x] >> dst_shift);
            }
        }
    }
}
*/
// uint8_t window_redraw(window_t *win)
// {
//   return win->x + win->w >= screen_x
//       && win->y + win->h >= screen_y
//       && win->x <= screen_x + OLED_W
//       && win->y <= screen_y + OLED_H
//       && !has_maximized_window
//       || win->flag & WINDOW_FLAG_MAXIMIZED;
// }