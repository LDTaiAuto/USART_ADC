#include "uart.h"

// ================== KHOI TAO USARTx ==================
void UART_Init(uint8_t uart, uint32_t baudrate)
{
    double USARTDIV;
    uint16_t mantissa, fraction;

    // ===== B1: Cap xung clock cho AFIO =====
    RCC->APB2ENR |= (1U << 0);  // AFIOEN = 1

    // ===== USART1 =====
    if (uart == 1U)
    {
        // B2: Cap xung USART1
        RCC->APB2ENR |= (1U << 14);  // USART1EN = 1
        RCC->APB2ENR |= (1U << 2);   // IOPAEN = 1

        // B3: Cau hinh chan PA9 (TX) va PA10 (RX)
        GPIOA->CRH &= ~(0xFFUL << 4);
        GPIOA->CRH |=  (0x0BUL << 4);  // PA9: TX -> AF push-pull, 50MHz
        GPIOA->CRH |=  (0x04UL << 8);  // PA10: RX -> input floating

        // B4: Tinh toan toc do baud (fck = 72 MHz)
        USARTDIV  = (double)72000000.0 / (16.0 * (double)baudrate);
        mantissa  = (uint16_t)USARTDIV;
        fraction  = (uint16_t)((USARTDIV - (double)mantissa) * 16.0);
        USART1->BRR = (uint16_t)((mantissa << 4) | (fraction & 0x0FU));

        // B5: 8 bit data, B6: 1 stop bit
        USART1->CR1 &= ~(1U << 12);
        USART1->CR2 &= ~((1U << 12) | (1U << 13));

        // B7, B8, B9: Enable TX, RX, USART
        USART1->CR1 |= (1U << 3) | (1U << 2) | (1U << 13);
    }

    // ===== USART2 =====
    else if (uart == 2U)
    {
        // B2: Cap xung USART2
        RCC->APB1ENR |= (1U << 17);
        RCC->APB2ENR |= (1U << 2);

        // B3: PA2 (TX), PA3 (RX)
        GPIOA->CRL &= ~(0xFFUL << 8);
        GPIOA->CRL |=  (0x0BUL << 8);   // PA2: TX
        GPIOA->CRL |=  (0x04UL << 12);  // PA3: RX

        // B4: Baudrate (fck = 36 MHz)
        USARTDIV  = (double)36000000.0 / (16.0 * (double)baudrate);
        mantissa  = (uint16_t)USARTDIV;
        fraction  = (uint16_t)((USARTDIV - (double)mantissa) * 16.0);
        USART2->BRR = (uint16_t)((mantissa << 4) | (fraction & 0x0FU));

        // B5: 8 bit data, B6: 1 stop bit
        USART2->CR1 &= ~(1U << 12);
        USART2->CR2 &= ~((1U << 12) | (1U << 13));

        // B7, B8, B9: Enable TX, RX, USART
        USART2->CR1 |= (1U << 3) | (1U << 2) | (1U << 13);
    }
}

// ================== TRUYEN 1 BYTE ==================
void UART_SendChar(uint8_t uart, char c)
{
    if (uart == 1U)
    {
        while ((USART1->SR & (1U << 7)) == 0U);  // TXE
        USART1->DR = (uint16_t)c;
        while ((USART1->SR & (1U << 6)) == 0U);  // TC
    }
    else if (uart == 2U)
    {
        while ((USART2->SR & (1U << 7)) == 0U);
        USART2->DR = (uint16_t)c;
        while ((USART2->SR & (1U << 6)) == 0U);
    }
}

// ================== NHAN 1 BYTE ==================
char UART_GetChar(uint8_t uart)
{
    char c = '\0'; // khoi tao mac dinh

    if (uart == 1U)
    {
        while ((USART1->SR & (1U << 5)) == 0U);  // RXNE
        c = (char)(USART1->DR & 0xFFU);
    }
    else if (uart == 2U)
    {
        while ((USART2->SR & (1U << 5)) == 0U);
        c = (char)(USART2->DR & 0xFFU);
    }
    return c;
}

// ================== TRUYEN CHUOI ==================
void UART_SendString(uint8_t uart, const char *str)
{
    while (*str)
        UART_SendChar(uart, *str++);
}

// ================== TRUYEN NHIEU BYTE ==================
void UART_SendData(uint8_t uart, uint8_t *pTxBuffer, uint32_t len)
{
    for (uint32_t i = 0; i < len; i++)
        UART_SendChar(uart, (char)pTxBuffer[i]);
}

// ================== NHAN NHIEU BYTE ==================
void UART_ReceiveData(uint8_t uart, uint8_t *pRxBuffer, uint32_t len)
{
    for (uint32_t i = 0; i < len; i++)
        pRxBuffer[i] = (uint8_t)UART_GetChar(uart);
}

// ================== HAM TRUYEN DU LIEU ==================
void UART_TransData(uint8_t uart, uint8_t *data, uint32_t len)
{
    for (uint32_t i = 0; i < len; i++)
    {
        if (uart == 1U)
        {
            while ((USART1->SR & (1U << 7)) == 0U); // TXE
            USART1->DR = (uint16_t)data[i];
        }
        else if (uart == 2U)
        {
            while ((USART2->SR & (1U << 7)) == 0U);
            USART2->DR = (uint16_t)data[i];
        }
    }

    if (uart == 1U)
        while ((USART1->SR & (1U << 6)) == 0U);
    else if (uart == 2U)
        while ((USART2->SR & (1U << 6)) == 0U);
}

// ================== HAM NHAN DU LIEU ==================
void UART_ReceiData(uint8_t uart, uint8_t *buffer, uint32_t len)
{
    for (uint32_t i = 0; i < len; i++)
    {
        if (uart == 1U)
        {
            while ((USART1->SR & (1U << 5)) == 0U); // RXNE
            buffer[i] = (uint8_t)(USART1->DR & 0xFFU);
        }
        else if (uart == 2U)
        {
            while ((USART2->SR & (1U << 5)) == 0U);
            buffer[i] = (uint8_t)(USART2->DR & 0xFFU);
        }
    }
}
