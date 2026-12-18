#ifndef __OLED_H
#define __OLED_H

#include "main.h"

void OLED_Init(void);
void OLED_Clear(void);
void OLED_ShowChar(uint8_t x, uint8_t page, char ch);
void OLED_ShowString(uint8_t x, uint8_t page, const char *str);
void OLED_ShowString2x(uint8_t x, uint8_t page, const char *str);
void OLED_DrawBar(uint8_t page, uint8_t x, uint8_t width, uint8_t percent);
void OLED_ShowNum(uint8_t x, uint8_t page, uint8_t num);

#endif