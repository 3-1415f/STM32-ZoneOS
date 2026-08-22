#ifndef __OLED_H
#define __OLED_H

#include "main.h"
#include "def.h"

#define OLED_I2C_ADDR  0x78
#define OLED_W         128
#define OLED_H         64
#define OLED_PAGES     (OLED_H / 8)


void OLED_Init();
void OLED_Clear(void);
void OLED_Refresh(void);
void OLED_FillRect(uint8_t x1, uint8_t y1, uint8_t x2, uint8_t y2);
void OLED_DrawRect(uint8_t x1, uint8_t y1, uint8_t x2, uint8_t y2);
void OLED_DrawHLine(uint8_t y, uint8_t x1, uint8_t x2);
void OLED_DrawVLine(uint8_t x, uint8_t y1, uint8_t y2);
void OLED_DrawChar(int8_t x, int8_t y, int8_t w, char ch);
void OLED_DrawString(int8_t x, int8_t y, int8_t w, const char *str);
void OLED_DrawInt(int8_t x, int8_t y, uint16_t n);

extern uint8_t oled_buf[OLED_PAGES][OLED_W];
extern const uint8_t font_data[95][5];

#endif