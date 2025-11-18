#ifndef __LCD_H
#define __LCD_H

#include "stm32f10x.h"
#include <stdint.h>

// ======= CAU HINH CAC CHAN LCD (CO THE THAY DOI TUY Y) =======
// Chan RS (Register Select)
#define LCD_RS_PORT   GPIOB
#define LCD_RS_PIN    0

// Chan EN (Enable)
#define LCD_EN_PORT   GPIOB
#define LCD_EN_PIN    1

// Cac chan du lieu D0 -> D7
#define LCD_D0_PORT   GPIOB
#define LCD_D0_PIN    8
#define LCD_D1_PORT   GPIOB
#define LCD_D1_PIN    9
#define LCD_D2_PORT   GPIOB
#define LCD_D2_PIN    10
#define LCD_D3_PORT   GPIOB
#define LCD_D3_PIN    11
#define LCD_D4_PORT   GPIOB
#define LCD_D4_PIN    12
#define LCD_D5_PORT   GPIOB
#define LCD_D5_PIN    13
#define LCD_D6_PORT   GPIOB
#define LCD_D6_PIN    14
#define LCD_D7_PORT   GPIOB
#define LCD_D7_PIN    15

// ======= NGUYEN MAU CAC HAM DIEU KHIEN LCD =======

// Khoi tao LCD (thiet lap che do, clear man hinh)
void LCD_Init(void);

// Gui lenh dieu khien (command) toi LCD
void LCD_Command(uint8_t cmd);

// Gui mot ky tu ra man hinh
void LCD_Char(char data);

// Gui chuoi ky tu ra man hinh
void LCD_Print(char *str);

// Xoa man hinh LCD
void LCD_Clear(void);

// Dat vi tri con tro (cot, hang)
void LCD_SetCursor(uint8_t col, uint8_t row);

void LCD_PrintInt(int num);

#endif

