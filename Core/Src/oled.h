#ifndef __OLED_H
#define __OLED_H

#include "main.h"

#define OLED_I2C_ADDR  0x78
#define OLED_W         128
#define OLED_H         64
#define OLED_PAGES     (OLED_H / 8)

void OLED_Cmd(uint8_t c);
void OLED_Init();
void OLED_Clear(void);
void OLED_Refresh(void);
void OLED_FillRect(uint8_t x1, uint8_t y1, uint8_t x2, uint8_t y2);
void OLED_DrawRect(uint8_t x1, uint8_t y1, uint8_t x2, uint8_t y2);
void OLED_DrawChar(uint8_t x, uint8_t y, char ch);
void OLED_DrawString(uint8_t x, uint8_t y, const char *str);
void OLED_DrawInt(uint8_t x, uint8_t y, uint16_t n);
void OLED_DrawBigChar(uint8_t x, uint8_t y, char ch);

extern uint8_t oled_buf[OLED_PAGES][OLED_W];

#endif