#include "UART.h"

char xdata UART_Buffer[20] = {0};
unsigned char xdata UART_RxFlag = 0;
unsigned char xdata UART_Index = 0;

unsigned char xdata VOFA_Buf[VOFA_BUF_SIZE] = {0};
unsigned char xdata VOFA_Index = 0;
bit VOFA_SendFlag = 0;

void UART_Init(void)
{
    SCON = 0x50;        // 8 位数据
    TMOD &= 0x0F;
    TMOD |= 0x20;       // 设置 Timer1 为模式 2 (8 位自动重载)
    PCON &= 0x7F;       
    TH1 = 0xFD;         
    TL1 = 0xFD;         // 9600 波特率
    TR1 = 1;
    ES = 1;
    EA = 1;
}

void VOFA_Send(unsigned int ad1, unsigned int ad2, unsigned int ad3)
{
    unsigned char *p;
    float f1, f2, f3;
    
    if(VOFA_SendFlag) return; // 如果正在发送，直接返回，避免数据冲突

    f1 = (float)ad1;
    f2 = (float)ad2;
    f3 = (float)ad3;

    // 将 float 转换为字节数组，按照 IEEE 754 格式存储在 VOFA_Buf 中
    p = (unsigned char*)&f1;
    VOFA_Buf[0]=*(p+3); VOFA_Buf[1]=*(p+2); VOFA_Buf[2]=*(p+1); VOFA_Buf[3]=*p;

    p = (unsigned char*)&f2;
    VOFA_Buf[4]=*(p+3); VOFA_Buf[5]=*(p+2); VOFA_Buf[6]=*(p+1); VOFA_Buf[7]=*p;

    p = (unsigned char*)&f3;
    VOFA_Buf[8]=*(p+3); VOFA_Buf[9]=*(p+2); VOFA_Buf[10]=*(p+1); VOFA_Buf[11]=*p;

    // 帧尾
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
        RI = 0;//重置标志位
        Res = SBUF;
        
        // 处理接收到的数据，直到遇到换行符或回车符，表示一条命令结束
        if(!UART_RxFlag) 
        {
            if(Res == '\n' || Res == '\r')
            {
                UART_Buffer[UART_Index] = '\0';
                UART_Index = 0;
                UART_RxFlag = 1; // 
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