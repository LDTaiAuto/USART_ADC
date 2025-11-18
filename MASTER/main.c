#include "stm32f10x.h"
#include "gpio.h"
#include "uart.h"
#include "lcd.h"

// ================== DINH NGHIA ==================
#define ID_SLAVE1     0x01    // Dia chi Slave 1
#define ID_SLAVE2     0x02    // Dia chi Slave 2
#define CMD_START     0x10    // Lenh bat dau gui du lieu
#define CMD_DATA_ADC  0x20    // Lenh du lieu ADC
#define CMD_BOUND     0x30    // Lenh gui nguong
#define FRAME_START   0xAA    // Byte bat dau khung truyen

// ================== KIEU DU LIEU ==================
typedef enum {
    btn_none = 0,     // Khong bam
    btn_slave1,       // Bam nut chon slave 1
    btn_slave2,       // Bam nut chon slave 2
    btn_bound1,       // Bam nut gui nguong slave 1
    btn_bound2        // Bam nut gui nguong slave 2
} state_btn;

// ================== BIEN TOAN CUC ==================
static volatile state_btn btnX = btn_none;    // Trang thai nut nhan
static uint8_t rxBuffer[5];                   // Bo dem nhan UART
static volatile uint8_t uart_flag = 0;        // Co bao nhan du lieu xong

static uint16_t adc_slave1 = 0;               // Gia tri ADC slave1
static uint16_t adc_slave2 = 0;               // Gia tri ADC slave2
static uint16_t bound_s1 = 3800;              // Gia tri nguong slave1
static uint16_t bound_s2 = 3600;              // Gia tri nguong slave2
static uint8_t active_slave = 0;              // Slave dang duoc chon

// ================== NGUYEN MAU HAM ==================
void GPIO_Config(void);
void EXTI_Config(void);
void Delay_ms(uint16_t ms);
void UART_Interrupt_Init(void);
void TRANS_frame(uint8_t id, uint8_t cmd, uint8_t d1, uint8_t d2);
void EXTI0_IRQHandler(void); 
void EXTI1_IRQHandler(void);
void EXTI2_IRQHandler(void);
void EXTI3_IRQHandler(void);
void USART1_IRQHandler(void);
	
// ================== HAM CAU HINH GPIO ==================
void GPIO_Config(void)
{
    // Cau hinh cac nut nhan PA0..PA3 o che do input keo len
    GPIO_Init(GPIOA,0,GPIO_MODE_INPUT,GPIO_CNF_INPUT_PU_PD); GPIO_WritePin(GPIOA,0,SET);
    GPIO_Init(GPIOA,1,GPIO_MODE_INPUT,GPIO_CNF_INPUT_PU_PD); GPIO_WritePin(GPIOA,1,SET);
    GPIO_Init(GPIOA,2,GPIO_MODE_INPUT,GPIO_CNF_INPUT_PU_PD); GPIO_WritePin(GPIOA,2,SET);
    GPIO_Init(GPIOA,3,GPIO_MODE_INPUT,GPIO_CNF_INPUT_PU_PD); GPIO_WritePin(GPIOA,3,SET);

    // Chan PA8 lam chan DE dieu khien truyen RS485
    GPIO_Init(GPIOA,8,GPIO_MODE_OUTPUT_50MHz,GPIO_CNF_GP_PP);
}

// ================== HAM CAU HINH NGOAI VI NGAT EXTI ==================
void EXTI_Config(void)
{
    RCC->APB2ENR |= RCC_APB2ENR_IOPAEN | RCC_APB2ENR_AFIOEN;

    // Cau hinh EXTI0..3 cho cac nut PA0..PA3
    AFIO->EXTICR[0] &= ~(0xFFFFu);
    EXTI->FTSR |= 0x0F; // Ngat suon xuong
    EXTI->IMR  |= 0x0F; // Cho phep ngat

    // Cho phep ngat trong NVIC
		Delay_ms(1);
    NVIC_EnableIRQ(EXTI0_IRQn);
    NVIC_EnableIRQ(EXTI1_IRQn);
    NVIC_EnableIRQ(EXTI2_IRQn);
    NVIC_EnableIRQ(EXTI3_IRQn);
}

// ================== CAC HAM PHUC VU NGAT NGOAI ==================
void EXTI0_IRQHandler(void){ if(EXTI->PR & 1){EXTI->PR|=1; btnX=btn_slave1;} }
void EXTI1_IRQHandler(void){ if(EXTI->PR & 2){EXTI->PR|=2; btnX=btn_slave2;} }
void EXTI2_IRQHandler(void){ if(EXTI->PR & 4){EXTI->PR|=4; btnX=btn_bound1;} }
void EXTI3_IRQHandler(void){ if(EXTI->PR & 8){EXTI->PR|=8; btnX=btn_bound2;} }

// ================== HAM DELAY ==================
void Delay_ms(uint16_t ms)
{
    RCC->APB2ENR |= RCC_APB2ENR_TIM1EN;
    TIM1->PSC = 7200 - 1;      // 72MHz / 7200 = 10kHz
    TIM1->ARR = 10*ms - 1;     // Tinh so dem tuong ung ms
    TIM1->CNT = 0; 
    TIM1->SR &= ~1;
    TIM1->CR1 |= TIM_CR1_CEN;
    while(!(TIM1->SR & 1));    // Doi cho den khi het thoi gian
    TIM1->CR1 &= ~TIM_CR1_CEN;
}

// ================== HAM CAU HINH UART CO NGAT ==================
void UART_Interrupt_Init(void)
{
    UART_Init(1,9600);          // UART1, toc do 9600bps
    USART1->CR1 |= (1<<5);      // Cho phep ngat nhan RXNEIE
    NVIC_EnableIRQ(USART1_IRQn);
}

// ================== HAM NGAT UART ==================
void USART1_IRQHandler(void)
{
    static uint8_t count = 0;
    static uint8_t temp[5];
    if(USART1->SR & (1<<5))     // Kiem tra co RXNE
    {
        uint8_t byte = USART1->DR;  // Doc du lieu
        if(count == 0 && byte != FRAME_START) return; // Kiem tra byte bat dau hop le
        temp[count++] = byte;
        if(count >= 5) // Da nhan du 5 byte (khung)
        {
            for(int i=0;i<5;i++) rxBuffer[i] = temp[i];
            count = 0;
            uart_flag = 1;      // Bao co du lieu moi
        }
    }
}

// ================== HAM GUI KHUNG LENH RS485 ==================
void TRANS_frame(uint8_t id, uint8_t cmd, uint8_t d1, uint8_t d2)
{
    uint8_t tx[5] = {FRAME_START, id, cmd, d1, d2};
    GPIO_WritePin(GPIOA,8,SET);    // DE=1 cho phep truyen
    Delay_ms(2);
    UART_TransData(1, tx, 5);      // Gui 5 byte
    while(!(USART1->SR & USART_SR_TC)); // Doi truyen xong
    Delay_ms(2);
    GPIO_WritePin(GPIOA,8,RESET);  // DE=0 chuyen sang nhan
}

// ================== HAM CHINH MAIN ==================
int main(void)
{
    // Khoi tao cac ngoai vi
    GPIO_Config();
    LCD_Init();
    UART_Interrupt_Init();
    EXTI_Config();

    __enable_irq();              // Cho phep ngat toan cuc
    LCD_Clear();
    LCD_Print("MASTER Ready");

    while(1)
    {
        // --- Xu ly nut nhan ---
        if(btnX != btn_none)
        {
            switch(btnX)
            {
                case btn_slave1: // Nut Slave1
                    active_slave = 1;
                    LCD_Clear(); LCD_Print("START S1");
                    TRANS_frame(ID_SLAVE1, CMD_START, 0, 0);
                    break;

                case btn_slave2: // Nut Slave2
                    active_slave = 2;
                    LCD_Clear(); LCD_Print("START S2");
                    TRANS_frame(ID_SLAVE2, CMD_START, 0, 0);
                    break;

                case btn_bound1: // Nut gui nguong Slave1
                    LCD_Clear(); LCD_Print("BOUND S1");
                    TRANS_frame(ID_SLAVE1, CMD_BOUND, (bound_s1>>8)&0xFF, bound_s1&0xFF);
                    break;

                case btn_bound2: // Nut gui nguong Slave2
                    LCD_Clear(); LCD_Print("BOUND S2");
                    TRANS_frame(ID_SLAVE2, CMD_BOUND, (bound_s2>>8)&0xFF, bound_s2&0xFF);
                    break;
								case btn_none: 
									break; 
            }
            btnX = btn_none; // Xoa co bam
        }

        // --- Xu ly du lieu nhan tu cac Slave ---
        if(uart_flag)
        {
            uart_flag = 0;
            uint16_t val = (((uint16_t)rxBuffer[3]<<8) | rxBuffer[4]); 

            // Kiem tra dia chi va lenh
            if(rxBuffer[1] == ID_SLAVE1 && rxBuffer[2] == CMD_DATA_ADC)
                adc_slave1 = val;

            if(rxBuffer[1] == ID_SLAVE2 && rxBuffer[2] == CMD_DATA_ADC)
                adc_slave2 = val;

            // Hien thi len LCD
            LCD_SetCursor(0,0);
            LCD_Print("S1:"); LCD_PrintInt(adc_slave1); LCD_Print("   ");
            LCD_SetCursor(0,1);
            LCD_Print("S2:"); LCD_PrintInt(adc_slave2); LCD_Print("   ");
        }

        Delay_ms(200); // Nghi ngan
    }
}
