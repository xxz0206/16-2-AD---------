#ifndef __UART_H__
#define __UART_H__

#include <REGX52.H>

extern char xdata UART_Buffer[20];
extern unsigned char xdata UART_RxFlag;
extern unsigned char xdata UART_Index;

// 3个float(12字节) + FireWater帧尾(4字节) = 16字节
#define VOFA_BUF_SIZE 16 
extern unsigned char xdata VOFA_Buf[VOFA_BUF_SIZE];
extern unsigned char xdata VOFA_Index;
extern bit VOFA_SendFlag;

void UART_Init(void);
void VOFA_SendAsync(unsigned int ad1, unsigned int ad2, unsigned int ad3); 

#endif