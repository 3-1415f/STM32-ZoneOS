#include "oled.h"
#include "i2c.h"
#include <string.h>

uint8_t oled_buf[OLED_PAGES][OLED_W];

static void I2C_Start(I2C_TypeDef *I2Cx, uint8_t DevAddr)
{
  while (LL_I2C_IsActiveFlag_BUSY(I2Cx));
  LL_I2C_GenerateStartCondition(I2Cx);
  while (!LL_I2C_IsActiveFlag_SB(I2Cx));
  LL_I2C_TransmitData8(I2Cx, DevAddr);
  while (!LL_I2C_IsActiveFlag_ADDR(I2Cx));
  LL_I2C_ClearFlag_ADDR(I2Cx);
}

inline static void I2C_Send(I2C_TypeDef *I2Cx, uint8_t data) {
  while (!LL_I2C_IsActiveFlag_TXE(I2Cx));
  LL_I2C_TransmitData8(I2Cx, data);
}

inline static void I2C_End(I2C_TypeDef *I2Cx) {
  while (!LL_I2C_IsActiveFlag_BTF(I2Cx));
  LL_I2C_GenerateStopCondition(I2Cx);
}

void OLED_Cmd(uint8_t data)
{
  I2C_Start(I2C1, OLED_I2C_ADDR);

  I2C_Send(I2C1, 0x00);
  I2C_Send(I2C1, data);

  I2C_End(I2C1);
}

void OLED_Init()
{
  LL_mDelay(100);

  OLED_Cmd(0xAE); //turn off oled panel
  OLED_Cmd(0x00); //set low column address
  OLED_Cmd(0x10); //set high column address
  OLED_Cmd(0x40); //set start line address  Set Mapping RAM Display Start Line (0x00~0x3F)
  OLED_Cmd(0x81); //set contrast control register
  OLED_Cmd(0xCF); //set SEG Output Current Brightness
  OLED_Cmd(0xA1); //Set SEG/Column Mapping
  OLED_Cmd(0xC8); //Set COM/Row Scan Direction
  OLED_Cmd(0xA6); //set normal display
  OLED_Cmd(0xA8); //set multiplex ratio(1 to 64)
  OLED_Cmd(0x3F); //1/64 duty
  OLED_Cmd(0xD3); //set display offset  Shift Mapping RAM Counter (0x00~0x3F)
  OLED_Cmd(0x00); //not offset
  OLED_Cmd(0xD5); //set display clock divide ratio/oscillator frequency
  OLED_Cmd(0x80); //set divide ratio, Set Clock as 100 Frames/Sec
  OLED_Cmd(0xD9); //set pre-charge period
  OLED_Cmd(0xF1); //Set Pre-Charge as 15 Clocks & Discharge as 1 Clock
  OLED_Cmd(0xDA); //set com pins hardware configuration
  OLED_Cmd(0x12);
  OLED_Cmd(0xDB); //set vcomh
  OLED_Cmd(0x40); //Set VCOM Deselect Level
  OLED_Cmd(0x20); //Set Page Addressing Mode (0x00/0x01/0x02)
  OLED_Cmd(0x00);
  OLED_Cmd(0x8D); //set Charge Pump enable/disable
  OLED_Cmd(0x14); //set(0x10) disable
  OLED_Cmd(0xA4); //Disable Entire Display On (0xa4/0xa5)
  OLED_Cmd(0xA6); //Disable Inverse Display On (0xa6/a7)
  OLED_Cmd(0xAF);

  OLED_Clear();
  OLED_Refresh();
}

void OLED_Refresh(void)
{
  OLED_Cmd(0x21); OLED_Cmd(0x00); OLED_Cmd(0x7F);  /* Column 0-127 */
  OLED_Cmd(0x22); OLED_Cmd(0x00); OLED_Cmd(0x07);  /* Page   0-7   */

  const uint8_t *end = (uint8_t *)oled_buf + OLED_W * OLED_PAGES;

  I2C_Start(I2C1, OLED_I2C_ADDR);
  I2C_Send(I2C1, 0x40);

  for (uint8_t *p = (uint8_t *)oled_buf; p < end; ++p)
    I2C_Send(I2C1, *p);

  I2C_End(I2C1);
}

void OLED_Clear(void) { memset(oled_buf, 0, sizeof(oled_buf)); }

/*
void OLED_SetPixel(uint8_t x, uint8_t y, uint8_t color)
{
  if (x >= OLED_W || y >= OLED_H) return;
  if (color) oled_buf[y >> 3][x] |=  (1 << (y & 7));
  else       oled_buf[y >> 3][x] &= ~(1 << (y & 7));
}
*/

void OLED_FillRect(uint8_t x1, uint8_t y1, uint8_t x2, uint8_t y2)
{
  if (x2 >= OLED_W) x2 = OLED_W - 1;
  if (y1 >= OLED_H) return;
  if (y2 >= OLED_H) y2 = OLED_H - 1;
  uint8_t p1 = y1 >> 3;
  uint8_t p2 = y2 >> 3;
  uint8_t b1 = 0xFF << (y1 & 7);
  uint8_t b2 = 0xFF >> (7 ^ (y2 & 7));
  if (p1 == p2)
    for (uint8_t x = x1; x <= x2; x++)
      oled_buf[p1][x] |= b1 & b2;
  else
    for (uint8_t x = x1; x <= x2; x++) {
      oled_buf[p1][x] |= b1;
      oled_buf[p2][x] |= b2;
      for (uint8_t p = p1 + 1; p < p2; p++)
        oled_buf[p][x] = 0xFF;
    }
}

void OLED_DrawRect(uint8_t x1, uint8_t y1, uint8_t x2, uint8_t y2)
{
  if (x1 > x2) { uint8_t t = x1; x1 = x2; x2 = t; }
  if (y1 > y2) { uint8_t t = y1; y1 = y2; y2 = t; }
  if (x1 >= OLED_W || y1 >= OLED_H || x2 >= OLED_W || y2 >= OLED_H) return;

  {
  uint8_t *p = oled_buf[y1 >> 3];
  uint8_t b = 1 << (y1 & 7);
  for (uint8_t x = x1; x <= x2; x++)
    p[x] |= b;
  p = oled_buf[y2 >> 3];
  b = 1 << (y2 & 7);
  for (uint8_t x = x1; x <= x2; x++)
    p[x] |= b;
  }

  uint8_t p1 = y1 >> 3;
  uint8_t p2 = y2 >> 3;
  uint8_t b1 = 0xFF << (y1 & 7);
  uint8_t b2 = 0xFF >> (7 ^ (y2 & 7));
  if (p1 == p2) {
    oled_buf[p1][x1] |= b1 & b2;
    oled_buf[p1][x2] |= b1 & b2;
  } else {
    oled_buf[p1][x1] |= b1;
    oled_buf[p1][x2] |= b1;
    oled_buf[p2][x1] |= b2;
    oled_buf[p2][x2] |= b2;
    for (uint8_t p = p1 + 1; p < p2; p++) {
      oled_buf[p][x1] = 0xFF;
      oled_buf[p][x2] = 0xFF;
    }
  }
}

void OLED_DrawHLine(uint8_t y, uint8_t x1, uint8_t x2)
{
  if (y >= OLED_H) return;
  if (x1 > x2) { uint8_t t = x1; x1 = x2; x2 = t; }

  uint8_t *p = oled_buf[y >> 3];
  uint8_t b = 1 << (y & 7);
  for (uint8_t x = x1; x <= x2; x++)
    p[x] |= b;
}

void OLED_DrawVLine(uint8_t x, uint8_t y1, uint8_t y2)
{
  if (x >= OLED_W) return;
  if (y1 > y2) { uint8_t t = y1; y1 = y2; y2 = t; }

  uint8_t p1 = y1 >> 3;
  uint8_t p2 = y2 >> 3;
  uint8_t b1 = 0xFF << (y1 & 7);
  uint8_t b2 = 0xFF >> (7 ^ (y2 & 7));
  if (p1 == p2) {
    oled_buf[p1][x] |= b1 & b2;
  } else {
    oled_buf[p1][x] |= b1;
    oled_buf[p2][x] |= b2;
    for (uint8_t p = p1 + 1; p < p2; p++)
      oled_buf[p][x] = 0xFF;
  }
}

static const char  font_map[] = " 0123456789ABCDEFGHILKMNOPRSTUVWY";
static const uint8_t font_data[] = {
  /* ' ' */ 0x00,0x00,0x00,0x00,0x00,
  /* '0' */ 0x3E,0x51,0x49,0x45,0x3E,
  /* '1' */ 0x00,0x42,0x7F,0x40,0x00,
  /* '2' */ 0x42,0x61,0x51,0x49,0x46,
  /* '3' */ 0x21,0x41,0x45,0x4B,0x31,
  /* '4' */ 0x18,0x14,0x12,0x7F,0x10,
  /* '5' */ 0x27,0x45,0x45,0x45,0x39,
  /* '6' */ 0x3C,0x4A,0x49,0x49,0x30,
  /* '7' */ 0x01,0x71,0x09,0x05,0x03,
  /* '8' */ 0x36,0x49,0x49,0x49,0x36,
  /* '9' */ 0x06,0x49,0x49,0x29,0x1E,
  /* 'A' */ 0x7E,0x11,0x11,0x11,0x7E,
  /* 'B' */ 0x7F,0x49,0x49,0x49,0x36,
  /* 'C' */ 0x3E,0x41,0x41,0x41,0x22,
  /* 'D' */ 0x7F,0x41,0x41,0x22,0x1C,
  /* 'E' */ 0x7F,0x49,0x49,0x49,0x41,
  /* 'F' */ 0x7F,0x09,0x09,0x09,0x01,
  /* 'G' */ 0x3E,0x41,0x49,0x49,0x3A,
  /* 'H' */ 0x7F,0x08,0x08,0x08,0x7F,
  /* 'I' */ 0x00,0x41,0x7F,0x41,0x00,
  /* 'L' */ 0x7F,0x40,0x40,0x40,0x40,
  /* 'K' */ 0x41,0x42,0x4C,0x78,0x48,
  /* 'M' */ 0x7F,0x02,0x0C,0x02,0x7F,
  /* 'N' */ 0x7F,0x04,0x08,0x10,0x7F,
  /* 'O' */ 0x3E,0x41,0x41,0x41,0x3E,
  /* 'P' */ 0x7F,0x09,0x09,0x09,0x06,
  /* 'R' */ 0x7F,0x09,0x09,0x09,0x76,
  /* 'S' */ 0x26,0x49,0x49,0x49,0x32,
  /* 'T' */ 0x01,0x01,0x7F,0x01,0x01,
  /* 'U' */ 0x7F,0x40,0x40,0x40,0x7F,
  /* 'V' */ 0x3F,0x40,0x40,0x40,0x3F,
  /* 'W' */ 0x63,0x14,0x08,0x14,0x63,
  /* 'Y' */ 0x01,0x06,0x78,0x06,0x01,
};

static const uint8_t *get_glyph(char ch)
{
  const char *p = font_map;
  do
    if (*p == ch)
      return font_data + (p - font_map) * 5;
  while (*++p);
  return font_data;
}

void OLED_DrawChar(uint8_t x, uint8_t y, char ch)
{
  if (y >= OLED_H) return;
  const uint8_t *g = get_glyph(ch);
  for (uint8_t i = 0; i < 5 && i < OLED_W - x; i++) {
    uint8_t row = g[i];
    oled_buf[y >> 3][x + i] ^=  row << (y & 7);
    if ((y & 7) > 1 && y <= OLED_H - 7)
    oled_buf[(y >> 3) + 1][x + i] ^=  row >> (8 - (y & 7));
  }
}

void OLED_DrawString(uint8_t x, uint8_t y, const char *s)
{
  while (*s) OLED_DrawChar(x, y, *s); x += 6; s++;
}

void OLED_DrawInt(uint8_t x, uint8_t y, uint16_t n)
{
    if (n == 0) { OLED_DrawChar(x, y, '0'); return; }
    uint16_t a = 10000;
    while (a > n) { a /= 10; }
    while (a) { OLED_DrawChar(x, y, '0' + n / a % 10); x += 6; a /= 10; }
}

void OLED_DrawBigChar(uint8_t x, uint8_t y, char ch)
{
  const uint8_t *g = get_glyph(ch);
  for (uint8_t r = 0; r < 5; r++) {
    uint8_t row = g[r];
    for (uint8_t c = 0; c < 7; c++) {
      if (row & (1 << c)) {
        //OLED_SetPixel(x + r*2,     y + c*2,     1);
        //OLED_SetPixel(x + r*2 + 1, y + c*2,     1);
        //OLED_SetPixel(x + r*2,     y + c*2 + 1, 1);
        //OLED_SetPixel(x + r*2 + 1, y + c*2 + 1, 1);
        oled_buf[(y + c*2    ) >> 3][x + r*2    ] ^=  (1 << ((y + c*2    ) & 7));
        oled_buf[(y + c*2    ) >> 3][x + r*2 + 1] ^=  (1 << ((y + c*2    ) & 7));
        oled_buf[(y + c*2 + 1) >> 3][x + r*2    ] ^=  (1 << ((y + c*2 + 1) & 7));
        oled_buf[(y + c*2 + 1) >> 3][x + r*2 + 1] ^=  (1 << ((y + c*2 + 1) & 7));
      }
    }
  }
}
