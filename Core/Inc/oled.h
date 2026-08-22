#ifndef __OLED_H
#define __OLED_H

#include "main.h"
#include "def.h"

#define OLED_I2C_ADDR  0x78
#define OLED_W         128
#define OLED_H         64
#define OLED_PAGES     (OLED_H / 8)

inline static void I2C_Send(I2C_TypeDef *I2Cx, uint8_t data) {
  while (!LL_I2C_IsActiveFlag_TXE(I2Cx));
  LL_I2C_TransmitData8(I2Cx, data);
}

inline static void I2C_End(I2C_TypeDef *I2Cx) {
  while (!LL_I2C_IsActiveFlag_BTF(I2Cx));
  LL_I2C_GenerateStopCondition(I2Cx);
}

void OLED_Init();
void OLED_Clear(void);
void OLED_Refresh(void);
void OLED_FillRect(uint8_t x1, uint8_t y1, uint8_t x2, uint8_t y2);
void OLED_DrawRect(uint8_t x1, uint8_t y1, uint8_t x2, uint8_t y2);
void OLED_DrawHLine(uint8_t y, uint8_t x1, uint8_t x2);
void OLED_DrawVLine(uint8_t x, uint8_t y1, uint8_t y2);
void OLED_DrawChar(int8_t x, int8_t y, char ch);
void OLED_DrawString(int8_t x, int8_t y, uint8_t w, const char *str);
void OLED_DrawInt(int8_t x, int8_t y, uint16_t n);
// void OLED_DrawBigChar(uint8_t x, uint8_t y, char ch);

extern uint8_t oled_buf[OLED_PAGES][OLED_W];
extern const uint8_t font_data[95][5];

#endif