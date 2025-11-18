#include "lcd.h"

// ====== HAM DELAY ms (TIM2) ======
static void Delay_ms(uint32_t ms)
{
    RCC->APB1ENR |= RCC_APB1ENR_TIM2EN;
    TIM2->PSC = 72 - 1;          // 1 tick = 1 us
    TIM2->ARR = ms * 1000 - 1;
    TIM2->CNT = 0;
    TIM2->SR &= ~(1 << 0);
    TIM2->CR1 |= (1 << 0);
    while (!(TIM2->SR & (1 << 0)));
    TIM2->CR1 &= ~(1 << 0);
}

// ====== CAU HINH 1 CHAN XUAT ======
static void GPIO_Config_Output(GPIO_TypeDef *port, uint8_t pin)
{
    // Bat clock tuong ung cho port (GPIOA=2, GPIOB=3, GPIOC=4,...)
    uint32_t portIndex = ((uint32_t)port - (uint32_t)GPIOA) / 0x400;
    RCC->APB2ENR |= (1 << (2 + portIndex));

    if (pin < 8) {
        port->CRL &= ~(0xFu << (pin * 4));
        port->CRL |=  (0x2u << (pin * 4)); // Output 2 MHz, push-pull
    } else {
        port->CRH &= ~(0xFu << ((pin - 8) * 4));
        port->CRH |=  (0x2u << ((pin - 8) * 4));
    }
}

// ====== GHI MUC LOGIC RA CHAN ======
static inline void GPIO_Write(GPIO_TypeDef *port, uint8_t pin, uint8_t val)
{
    if (val)
        port->BSRR = (1 << pin);
    else
        port->BRR  = (1 << pin);
}

// ====== GUI 8 BIT DU LIEU RA CAC CHAN D0–D7 ======
static void LCD_Send8Bit(uint8_t data)
{
    GPIO_Write(LCD_D0_PORT, LCD_D0_PIN, data & (1 << 0));
    GPIO_Write(LCD_D1_PORT, LCD_D1_PIN, data & (1 << 1));
    GPIO_Write(LCD_D2_PORT, LCD_D2_PIN, data & (1 << 2));
    GPIO_Write(LCD_D3_PORT, LCD_D3_PIN, data & (1 << 3));
    GPIO_Write(LCD_D4_PORT, LCD_D4_PIN, data & (1 << 4));
    GPIO_Write(LCD_D5_PORT, LCD_D5_PIN, data & (1 << 5));
    GPIO_Write(LCD_D6_PORT, LCD_D6_PIN, data & (1 << 6));
    GPIO_Write(LCD_D7_PORT, LCD_D7_PIN, data & (1 << 7));
}

// ====== XUNG KICH EN ======
static void LCD_PulseEN(void)
{
    GPIO_Write(LCD_EN_PORT, LCD_EN_PIN, 1);
    Delay_ms(1);
    GPIO_Write(LCD_EN_PORT, LCD_EN_PIN, 0);
    Delay_ms(1);
}

// ====== GUI LENH ======
void LCD_Command(uint8_t cmd)
{
    GPIO_Write(LCD_RS_PORT, LCD_RS_PIN, 0);
    LCD_Send8Bit(cmd);
    LCD_PulseEN();
    Delay_ms(2);
}

// ====== GUI KY TU ======
void LCD_Char(char data)
{
    GPIO_Write(LCD_RS_PORT, LCD_RS_PIN, 1);
    LCD_Send8Bit(data);
    LCD_PulseEN();
    Delay_ms(2);
}

// ====== HIEN THI CHUOI ======
void LCD_Print(char *str)
{
    while (*str) LCD_Char(*str++);
}

// ====== XOA MAN HINH ======
void LCD_Clear(void)
{
    LCD_Command(0x01);
    Delay_ms(2);
}

// ====== DAT CON TRO ======
void LCD_SetCursor(uint8_t col, uint8_t row)
{
    uint8_t addr = (row == 0) ? (0x80 + col) : (0xC0 + col);
    LCD_Command(addr);
}

// ====== HAM IN SO NGUYEN ======
void LCD_PrintInt(int num)
{
    char buf[12];
    int i = 0;

    // In so 0
    if (num == 0) {
        LCD_Char('0');
        LCD_Char(' ');
        LCD_Char(' ');
        LCD_Char(' ');
        return;
    }

    // Neu la so am
    if (num < 0) {
        LCD_Char('-');
        num = -num;
    }

    // Tach tung chu so (dao nguoc)
    while (num > 0 && i < sizeof(buf) - 1) {
        buf[i++] = (num % 10) + '0';
        num /= 10;
    }

    // In nguoc lai
    while (i > 0) {
        LCD_Char(buf[--i]);
    }

    // Chen khoang trang de xoa ky tu thua cu
    LCD_Char(' ');
    LCD_Char(' ');
}

// ====== KHOI TAO LCD ======
void LCD_Init(void)
{
    // Cau hinh tat ca cac chan la OUTPUT
    GPIO_Config_Output(LCD_RS_PORT, LCD_RS_PIN);
    GPIO_Config_Output(LCD_EN_PORT, LCD_EN_PIN);
    GPIO_Config_Output(LCD_D0_PORT, LCD_D0_PIN);
    GPIO_Config_Output(LCD_D1_PORT, LCD_D1_PIN);
    GPIO_Config_Output(LCD_D2_PORT, LCD_D2_PIN);
    GPIO_Config_Output(LCD_D3_PORT, LCD_D3_PIN);
    GPIO_Config_Output(LCD_D4_PORT, LCD_D4_PIN);
    GPIO_Config_Output(LCD_D5_PORT, LCD_D5_PIN);
    GPIO_Config_Output(LCD_D6_PORT, LCD_D6_PIN);
    GPIO_Config_Output(LCD_D7_PORT, LCD_D7_PIN);

    Delay_ms(0);
    LCD_Command(0x38); // 8 bit, 2 dong, font 5x8
    LCD_Command(0x0C); // Hien thi ON, con tro OFF
    LCD_Command(0x06); // Dich con tro sang phai
    LCD_Command(0x01); // Xoa man hinh
    Delay_ms(2);
}
