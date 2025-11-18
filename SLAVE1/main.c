#include "stm32f10x.h"
#include "gpio.h"
#include "uart.h"
#include "lcd.h"

// ================== DINH NGHIA ==================
#define ID_SLAVE1     0x01        // Dia chi Slave1
#define CMD_START     0x10        // Lenh bat dau do ADC
#define CMD_DATA_ADC  0x20        // Gui du lieu ADC ve master
#define CMD_BOUND     0x30        // Cap nguong tu master
#define FRAME_START   0xAA        // Byte bat dau khung truyen

// ================== BIEN TOAN CUC ==================
static volatile uint8_t uart_flag = 0;   // Co bao nhan xong UART
static uint8_t rxBuffer[5];              // Bo dem nhan UART
static uint16_t adc_val = 0;             // Gia tri ADC
static uint16_t adc_bound = 4000;        // Gia tri nguong
static uint8_t run_adc = 0;              // Co cho phep do ADC
static uint8_t run_bound = 0;            // Co dieu khien nguong LED

// ================== NGUYEN MAU HAM ==================
void GPIO_Config(void);
void ADC1_Init(void);
uint16_t ADC1_Read(uint8_t ch);
void Delay_ms(uint16_t ms);
void UART_Interrupt_Init(void);
void USART1_IRQHandler(void);
void TRANS_frame(uint8_t id,uint8_t cmd,uint8_t d1,uint8_t d2);
void PWM_TIM3_Init(void);
void PWM_SetDuty(uint16_t duty);

// ================== CAU HINH GPIO ==================
void GPIO_Config(void)
{
    GPIO_Init(GPIOA,0,GPIO_MODE_INPUT,GPIO_CNF_ANALOG); // PA0 lam kenh ADC
    GPIO_Init(GPIOA,8,GPIO_MODE_OUTPUT_50MHz,GPIO_CNF_GP_PP); // PA8: DE RS485
}

// ================== CAU HINH PWM (TIM3_CH1 - PA6) ==================
void PWM_TIM3_Init(void)
{
    RCC->APB1ENR |= RCC_APB1ENR_TIM3EN; // Cap clock cho TIM3
    RCC->APB2ENR |= RCC_APB2ENR_IOPAEN; // Cap clock cho GPIOA

    // Cau hinh PA6 la chan PWM (AF push-pull)
    GPIOA->CRL &= ~(0xF << (6 * 4));
    GPIOA->CRL |=  (0xB << (6 * 4));    // AF Output 50MHz

    TIM3->PSC = 72 - 1;       // 72MHz / 72 = 1MHz (tick = 1us)
    TIM3->ARR = 1000 - 1;     // Chu ky PWM = 1ms ? 1kHz
    TIM3->CCR1 = 0;           // Duty ban dau = 0%

    TIM3->CCMR1 |= (6 << 4);  // PWM mode 1 (OC1M=110)
    TIM3->CCMR1 |= (1 << 3);  // Cho phep preload CCR1
    TIM3->CCER  |= 1;         // Enable output CH1
    TIM3->CR1   |= (1 << 7);  // ARPE enable
    TIM3->EGR   |= 1;         // Update event
    TIM3->CR1   |= 1;         // Bat timer
}

// Ham thay doi duty cycle (0–1000)
void PWM_SetDuty(uint16_t duty)
{
    if (duty > 1000) duty = 1000;
    TIM3->CCR1 = duty;
}

// ================== CAU HINH ADC ==================
void ADC1_Init(void)
{
    RCC->APB2ENR |= RCC_APB2ENR_ADC1EN;
    RCC->CFGR &= ~(0x3 << 14);
    RCC->CFGR |=  (0x2 << 14);  // PCLK2/6 = 12MHz

    ADC1->CR2 |= (1 << 0);      // Bat ADC
    ADC1->CR2 |= (1 << 3);      // Reset calibration
    while (ADC1->CR2 & (1 << 3));
    ADC1->CR2 |= (1 << 0);      // Bat lai ADC
}

// Doc gia tri ADC
uint16_t ADC1_Read(uint8_t ch)
{
    ADC1->SQR3 = ch;
    ADC1->CR2 |= (1 << 22);         // Start conversion
    while (!(ADC1->SR & (1 << 1))); // Cho den khi EOC
    return ADC1->DR;
}

// ================== DELAY ==================
void Delay_ms(uint16_t ms)
{
    RCC->APB2ENR |= RCC_APB2ENR_TIM1EN;
    TIM1->PSC = 7200 - 1; TIM1->ARR = 10 * ms - 1;
    TIM1->CNT = 0; TIM1->SR &= ~1;
    TIM1->CR1 |= TIM_CR1_CEN;
    while (!(TIM1->SR & 1));
    TIM1->CR1 &= ~TIM_CR1_CEN;
}

// ================== UART NGAT ==================
void UART_Interrupt_Init(void)
{
    UART_Init(1,9600);
    USART1->CR1 |= (1<<5); // RX interrupt enable
    NVIC_EnableIRQ(USART1_IRQn);
}

void USART1_IRQHandler(void)
{
    static uint8_t count = 0;
    static uint8_t temp[5];

    if (USART1->SR & (1 << 5))
    {
        uint8_t byte = USART1->DR;

        if (count == 0 && byte != FRAME_START)
            return;

        temp[count++] = byte;

        if (count >= 5)
        {
            for (int i=0; i<5; i++) rxBuffer[i] = temp[i];
            count = 0;
            uart_flag = 1;
        }
    }
}

// ================== GUI DU LIEU LEN MASTER ==================
void TRANS_frame(uint8_t id,uint8_t cmd,uint8_t d1,uint8_t d2)
{
    uint8_t tx[5] = {FRAME_START,id,cmd,d1,d2};
    GPIO_WritePin(GPIOA,8,SET);
    Delay_ms(2);
    UART_TransData(1,tx,5);
    while(!(USART1->SR & USART_SR_TC));
    Delay_ms(2);
    GPIO_WritePin(GPIOA,8,RESET);
}

// ================== HAM MAIN ==================
int main(void)
{
    LCD_Init();
    GPIO_Config();
    ADC1_Init();
    UART_Interrupt_Init();
    PWM_TIM3_Init();
    __enable_irq();

    LCD_Clear();
    LCD_Print("SLAVE1 Ready");

    while (1)
    {
        // --- Kiem tra co nhan du lieu UART ---
        if (uart_flag)
        {
            uart_flag = 0;
            if (rxBuffer[1] == ID_SLAVE1)
            {
                if (rxBuffer[2] == CMD_START)
                    run_adc = 1;
                else if (rxBuffer[2] == CMD_BOUND)
                {
                    adc_bound = ((uint16_t)rxBuffer[3] << 8) | rxBuffer[4];
                    run_bound = 1;
                }
            }
        }

        // --- Do ADC va gui ve Master ---
        if (run_adc)
        {
            Delay_ms(10);
            adc_val = ADC1_Read(0);
            uint8_t h = (adc_val >> 8) & 0xFF;
            uint8_t l = adc_val & 0xFF;
            TRANS_frame(ID_SLAVE1, CMD_DATA_ADC, h, l);

            LCD_SetCursor(0,0);
            LCD_Print("S1:"); LCD_PrintInt(adc_val); LCD_Print("     ");
        }

        // --- Dieu khien LED PWM ---
        if (run_bound)
        {
            if (adc_val > adc_bound)
                PWM_SetDuty(700); // LED sang 70% duty
            else
                PWM_SetDuty(0);   // Tat LED

            LCD_SetCursor(0,1);
            LCD_Print("Bound:"); LCD_PrintInt(adc_bound);
        }
    }
}
