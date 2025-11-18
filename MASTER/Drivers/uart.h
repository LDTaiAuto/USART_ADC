#ifndef __UART_H
#define __UART_H

#include "stm32f10x.h"
#include <stdint.h>

// Ham khoi tao UART
void UART_Init(uint8_t uart, uint32_t baudrate);

// Ham truyen 1 ky tu
void UART_SendChar(uint8_t uart, char c);

// Ham nhan 1 ky tu
char UART_GetChar(uint8_t uart);

// Ham truyen chuoi
void UART_SendString(uint8_t uart, const char *str);

// Ham truyen nhieu byte (muc co ban)
void UART_SendData(uint8_t uart, uint8_t *pTxBuffer, uint32_t len);

// Ham nhan nhieu byte (muc co ban)
void UART_ReceiveData(uint8_t uart, uint8_t *pRxBuffer, uint32_t len);

// Ham truyen du lieu (muc cao hon)
void UART_TransData(uint8_t uart, uint8_t *data, uint32_t len);

// Ham nhan du lieu (muc cao hon)
void UART_ReceiData(uint8_t uart, uint8_t *buffer, uint32_t len);

#endif
