#include <REGX52.H>
#include <string.h>
#include <stdlib.h>
#include "UART.h"
#include "LCD1602.h"
#include "XPT2046.h"  

unsigned int xdata AD1 = 0, AD2 = 0, AD3 = 0;
unsigned int xdata Threshold = 100;
unsigned char xdata PWM_Duty = 50;  // 占空比 (范围 0~100)
unsigned char xdata PWM_Freq = 1;   //  频率 (范围 1~10Hz)

volatile unsigned long idata System_Ticks = 0;// 系统时钟计数器，每 1ms 增加 1

void Timer0_Init(void)
{
    TMOD &= 0xF0; 
    TMOD |= 0x01; // 设置 Timer0 为模式 1 (16 位定时器)
    TL0 = 0x66;   
    TH0 = 0xFC;   // 1ms
    TF0 = 0;      
    ET0 = 1;      
    TR0 = 1;      
    EA = 1;       
}

void main()
{
    unsigned long last_sample_time = 0;// 上次采样时间戳
    unsigned long last_lcd_time = 0;
    
    unsigned char channel_select = 0; 
    unsigned char pwm_count = 0;      

    LCD_Init();
    UART_Init();
    Timer0_Init(); 

    while(1)
    {
        // 1. 处理 UART 命令
        if(UART_RxFlag)
        {
            if(strncmp(UART_Buffer, "Threshold=", 10) == 0) //检查是否出现了 "Threshold=" 命令
            {
                Threshold = atoi(&UART_Buffer[10]);//将字符串转换为整数并存储在 Threshold 变量中
            }
            else if(strncmp(UART_Buffer, "PWM=", 4) == 0)
            {
                PWM_Duty = atoi(&UART_Buffer[4]);
                if(PWM_Duty > 100) PWM_Duty = 100; 
            }
            else if(strncmp(UART_Buffer, "Freq=", 5) == 0)
            {
                PWM_Freq = atoi(&UART_Buffer[5]);
                if(PWM_Freq > 10) PWM_Freq = 10; 
                if(PWM_Freq < 1)  PWM_Freq = 1;
            }
            memset(UART_Buffer, 0, sizeof(UART_Buffer)); // 清空缓冲区
            UART_RxFlag = 0;
        }

        // 2. 定时采样和控制输出
        if(System_Ticks - last_sample_time >= 10)
        {
            last_sample_time = System_Ticks;

            switch(channel_select)
            {
                case 0:
                    pwm_count += (PWM_Freq * 5);
                    if(pwm_count >= 100) pwm_count = 0; 
                    // 根据占空比控制 P1.0 输出
                    P1_0 = (pwm_count < PWM_Duty) ? 1 : 0; 
                    channel_select = 1; 
                    break;
                case 1: // 负责“输入”
   
                    AD1 = XPT2046_ReadAD(XPT2046_AUX); 
                    channel_select = 2;
                    break;
                case 2:
                    AD2 = XPT2046_ReadAD(XPT2046_VBAT); 
                    channel_select = 3;
                    break;

                case 3:
                    AD3 = XPT2046_ReadAD(XPT2046_XP); 
                    channel_select = 4;
                    break;

                case 4:
                    P2_0 = (AD1 > Threshold) ? 0 : 1;
                    VOFA_SendAsync(AD1, AD2, AD3); 
                    
                    channel_select = 0; 
                    break;
            }
        }

        // 3. LCD ��Ƶ��ʾ (ʵʱ��Ƶ�ʺ�ռ�ձ�)
        if(System_Ticks - last_lcd_time >= 300)
        {
            last_lcd_time = System_Ticks;
            LCD_ShowString(1, 1, "AD:");
            LCD_ShowNum(1, 4, AD1, 3);
            LCD_ShowString(1, 10, "FR:"); //频率
            LCD_ShowNum(1, 13, PWM_Freq, 2);
            LCD_ShowString(2, 1, "TH:");//阈值
            LCD_ShowNum(2, 4, Threshold, 3);
            LCD_ShowString(2, 10, "PW:"); // 占空比
            LCD_ShowNum(2, 13, PWM_Duty, 3);
        }
    }
}

// 1ms调用一次
void Timer0_Routine() interrupt 1
{
    TL0 = 0x66; TH0 = 0xFC;
    System_Ticks++; 
}