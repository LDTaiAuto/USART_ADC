#ifndef __GPIO_H
#define __GPIO_H

#include "stm32f10x.h"
#include <stdint.h>

// ================== CAC KIEU DU LIEU ENUM ==================

// Mode cua chan GPIO
typedef enum {
    GPIO_MODE_INPUT        = 0x00,  // Che do input
    GPIO_MODE_OUTPUT_10MHz = 0x01,  // Output toc do 10MHz
    GPIO_MODE_OUTPUT_2MHz  = 0x02,  // Output toc do 2MHz
    GPIO_MODE_OUTPUT_50MHz = 0x03   // Output toc do 50MHz
} GPIO_Mode_t;

// Cau hinh CNF cua chan GPIO
typedef enum {
    GPIO_CNF_GP_PP       = 0x00,  // Output kieu push-pull
    GPIO_CNF_GP_OD       = 0x01,  // Output kieu open-drain
    GPIO_CNF_AF_PP       = 0x02,  // Output chuc nang thay the push-pull
    GPIO_CNF_AF_OD       = 0x03,  // Output chuc nang thay the open-drain

    GPIO_CNF_ANALOG      = 0x00,  // Input analog
    GPIO_CNF_FLOATING    = 0x01,  // Input floating
    GPIO_CNF_INPUT_PU_PD = 0x02   // Input co pull-up hoac pull-down
} GPIO_CNF_t;

// Cau truc khoi tao GPIO
typedef struct
{
    GPIO_TypeDef *PORT;   // Port (VD: GPIOA, GPIOB, GPIOC)
    uint8_t PIN;          // So chan (0 -> 15)
    GPIO_Mode_t MODE;     // Che do MODE
    GPIO_CNF_t CNF;       // Kieu CNF
} GPIO_InitTypeDef;

// ================== CAC HAM NGUYEN MAU ==================
void GPIO_PIN_Init(GPIO_InitTypeDef *gpio);  // Khoi tao 1 chan
void GPIO_PORT_Init(GPIO_TypeDef *PORT, uint8_t start_pin, uint8_t end_pin,
                    GPIO_Mode_t MODE, GPIO_CNF_t CNF);  // Khoi tao nhieu chan
void GPIO_WritePin(GPIO_TypeDef *PORT, uint8_t PIN, uint8_t state); // Ghi chan
uint8_t GPIO_ReadPin(GPIO_TypeDef *PORT, uint8_t PIN);              // Doc chan
void GPIO_TogglePin(GPIO_TypeDef *PORT, uint8_t PIN);               // Dao chan
void GPIO_Init(GPIO_TypeDef *PORT, uint8_t PIN, GPIO_Mode_t MODE, GPIO_CNF_t CNF); // Goi ngan gon

#endif

