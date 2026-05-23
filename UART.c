#include "UART.h"

char xdata UART_Buffer[20] = {0};
unsigned char xdata UART_RxFlag = 0;
unsigned char xdata UART_Index = 0;

unsigned char xdata VOFA_Buf[VOFA_BUF_SIZE] = {0};
unsigned char xdata VOFA_Index = 0;
bit VOFA_SendFlag = 0;

void UART_Init(void)
{
    SCON = 0x50;        
    TMOD &= 0x0F;
    TMOD |= 0x20;       
    PCON &= 0x7F;       
    TH1 = 0xFD;         
    TL1 = 0xFD;
    TR1 = 1;
    ES = 1;
    EA = 1;
}

void VOFA_SendAsync(unsigned int ad1, unsigned int ad2, unsigned int ad3)
{
    unsigned char *p;
    float f1, f2, f3;
    
    if(VOFA_SendFlag) return; 

    f1 = (float)ad1;
    f2 = (float)ad2;
    f3 = (float)ad3;

    // 大端转小端（你原本的这部分字节序转换非常正确，适合Keil C51的环境）
    p = (unsigned char*)&f1;
    VOFA_Buf[0]=*(p+3); VOFA_Buf[1]=*(p+2); VOFA_Buf[2]=*(p+1); VOFA_Buf[3]=*p;

    p = (unsigned char*)&f2;
    VOFA_Buf[4]=*(p+3); VOFA_Buf[5]=*(p+2); VOFA_Buf[6]=*(p+1); VOFA_Buf[7]=*p;

    p = (unsigned char*)&f3;
    VOFA_Buf[8]=*(p+3); VOFA_Buf[9]=*(p+2); VOFA_Buf[10]=*(p+1); VOFA_Buf[11]=*p;

    // 【关键修复】：追加 VOFA FireWater 协议标准帧尾 (0x00 0x00 0x80 0x7F)
    VOFA_Buf[12] = 0x00;
    VOFA_Buf[13] = 0x00;
    VOFA_Buf[14] = 0x80;
    VOFA_Buf[15] = 0x7F;

    VOFA_Index = 0;
    VOFA_SendFlag = 1;
    
    ES = 0; 
    SBUF = VOFA_Buf[VOFA_Index++]; 
    ES = 1; 
}

void UART_Routine() interrupt 4
{
    unsigned char Res;
    if(RI)
    {
        RI = 0;
        Res = SBUF;
        
        // 【关键修复】：如果 main 还没处理完上一条指令(UART_RxFlag还是1)，则丢弃新数据
        // 防止 strncmp 过程中缓冲区被并发篡改
        if(!UART_RxFlag) 
        {
            if(Res == '\n' || Res == '\r')
            {
                UART_Buffer[UART_Index] = '\0';
                UART_Index = 0;
                UART_RxFlag = 1; // 移交给 main 处理，处理完前锁死接收
            }
            else
            {
                if(UART_Index < 19) 
                {
                    UART_Buffer[UART_Index++] = Res;
                }
            }
        }
    }

    if(TI)
    {
        TI = 0; 
        if(VOFA_SendFlag)
        {
            if(VOFA_Index < VOFA_BUF_SIZE)
            {
                SBUF = VOFA_Buf[VOFA_Index++]; 
            }
            else
            {
                VOFA_SendFlag = 0; 
            }
        }
    }
}