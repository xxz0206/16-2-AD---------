#include <REGX52.H>
#include <string.h>
#include <stdlib.h>
#include "UART.h"
#include "LCD1602.h"
#include "XPT2046.h"  

// -------------------------
// 全局变量定义
// -------------------------
unsigned int xdata AD1 = 0, AD2 = 0, AD3 = 0;
unsigned int xdata Threshold = 100;
unsigned char xdata PWM_Duty = 50;  // 占空比 (0~100)
unsigned char xdata PWM_Freq = 1;   // 【新增】频率 (单位: Hz, 范围 1~10)

// 系统核心时间戳（1ms 触发一次）
volatile unsigned long idata System_Ticks = 0;

void Timer0_Init(void)
{
    TMOD &= 0xF0; 
    TMOD |= 0x01; // 16位定时器
    TL0 = 0x66;   
    TH0 = 0xFC;   // 精准 1ms 中断初值
    TF0 = 0;      
    ET0 = 1;      
    TR0 = 1;      
    EA = 1;       
}

void main()
{
    unsigned long last_sample_time = 0;
    unsigned long last_lcd_time = 0;
    
    unsigned char channel_select = 0; 
    unsigned char pwm_count = 0;      // 范围 0~99

    LCD_Init();
    UART_Init();
    Timer0_Init(); 

    while(1)
    {
        // 1. 串口指令解析（新增 Freq 频率解析）
        if(UART_RxFlag)
        {
            if(strncmp(UART_Buffer, "Threshold=", 10) == 0) 
            {
                Threshold = atoi(&UART_Buffer[10]);
            }
            else if(strncmp(UART_Buffer, "PWM=", 4) == 0)
            {
                PWM_Duty = atoi(&UART_Buffer[4]);
                if(PWM_Duty > 100) PWM_Duty = 100; 
            }
            else if(strncmp(UART_Buffer, "Freq=", 5) == 0)
            {
                // 【核心修改】：解析频率指令
                PWM_Freq = atoi(&UART_Buffer[5]);
                // 受时分复用限制，10ms状态机最高建议调到 10Hz，否则波形点太少会失真
                if(PWM_Freq > 10) PWM_Freq = 10; 
                if(PWM_Freq < 1)  PWM_Freq = 1;
            }
            memset(UART_Buffer, 0, sizeof(UART_Buffer)); 
            UART_RxFlag = 0;
        }

        // 2. 时分复用多通道采样任务（每 10ms 步进一次）
        if(System_Ticks - last_sample_time >= 10)
        {
            last_sample_time = System_Ticks;

            switch(channel_select)
            {
                case 0:
                    // 【核心修改】：通过频率改变 pwm_count 的自增步伐
                    // 状态机每 40ms 才会回到 case 0 一次，所以每次步进值为 PWM_Freq * 4
                    pwm_count += (PWM_Freq * 4);
                    if(pwm_count >= 100) pwm_count = 0; 
                    
                    // 动态比较生成方波
                    P1_0 = (pwm_count < PWM_Duty) ? 1 : 0; 

                    // 捕捉引脚状态映射到波形
                    AD1 = (P1_0 == 1) ? 150 : 0; 
                    
                    channel_select = 1; 
                    break;

                case 1:
                    AD2 = XPT2046_ReadAD(XPT2046_VBAT); 
                    channel_select = 2;
                    break;

                case 2:
                    AD3 = XPT2046_ReadAD(XPT2046_AUX); 
                    channel_select = 3;
                    break;

                case 3:
                    P2_0 = (AD1 > Threshold) ? 0 : 1;

                    // 打包发送
                    VOFA_SendAsync(AD1, AD2, AD3); 
                    
                    channel_select = 0; 
                    break;
            }
        }

        // 3. LCD 低频显示 (实时看频率和占空比)
        if(System_Ticks - last_lcd_time >= 300)
        {
            last_lcd_time = System_Ticks;
            LCD_ShowString(1, 1, "AD:");
            LCD_ShowNum(1, 4, AD1, 3);
            LCD_ShowString(1, 10, "FR:"); // 实时显示当前频率
            LCD_ShowNum(1, 13, PWM_Freq, 2);
            LCD_ShowString(2, 1, "TH:");
            LCD_ShowNum(2, 4, Threshold, 3);
            LCD_ShowString(2, 10, "PW:"); // 实时显示当前占空比
            LCD_ShowNum(2, 13, PWM_Duty, 3);
        }
    }
}

// 核心时间戳中断
void Timer0_Routine() interrupt 1
{
    TL0 = 0x66; TH0 = 0xFC;
    System_Ticks++; 
}