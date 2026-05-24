#include <REGX52.H>
#include <string.h>
#include <stdlib.h>
#include "UART.h"
#include "LCD1602.h"
#include "XPT2046.h"  

// -------------------------
// ȫ�ֱ�������
// -------------------------
unsigned int xdata AD1 = 0, AD2 = 0, AD3 = 0;
unsigned int xdata Threshold = 100;
unsigned char xdata PWM_Duty = 50;  // ռ�ձ� (0~100)
unsigned char xdata PWM_Freq = 1;   // ��������Ƶ�� (��λ: Hz, ��Χ 1~10)

// ϵͳ����ʱ�����1ms ����һ�Σ�
volatile unsigned long idata System_Ticks = 0;

void Timer0_Init(void)
{
    TMOD &= 0xF0; 
    TMOD |= 0x01; // 16λ��ʱ��
    TL0 = 0x66;   
    TH0 = 0xFC;   // ��׼ 1ms �жϳ�ֵ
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
    unsigned char pwm_count = 0;      // ��Χ 0~99

    LCD_Init();
    UART_Init();
    Timer0_Init(); 

    while(1)
    {
        // 1. ����ָ����������� Freq Ƶ�ʽ�����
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
                // �������޸ġ�������Ƶ��ָ��
                PWM_Freq = atoi(&UART_Buffer[5]);
                // ��ʱ�ָ������ƣ�10ms״̬����߽������ 10Hz�������ε�̫�ٻ�ʧ��
                if(PWM_Freq > 10) PWM_Freq = 10; 
                if(PWM_Freq < 1)  PWM_Freq = 1;
            }
            memset(UART_Buffer, 0, sizeof(UART_Buffer)); 
            UART_RxFlag = 0;
        }

        // 2. ʱ�ָ��ö�ͨ����������ÿ 10ms ����һ�Σ�
        if(System_Ticks - last_sample_time >= 10)
        {
            last_sample_time = System_Ticks;

            switch(channel_select)
            {
                case 0:
                    // �������޸ġ���ͨ��Ƶ�ʸı� pwm_count ����������
                    // ״̬��ÿ 40ms �Ż�ص� case 0 һ�Σ�����ÿ�β���ֵΪ PWM_Freq * 4
                    pwm_count += (PWM_Freq * 4);
                    if(pwm_count >= 100) pwm_count = 0; 
                    
                    // ��̬�Ƚ����ɷ���
                    P1_0 = (pwm_count < PWM_Duty) ? 1 : 0; 

                    // ��׽����״̬ӳ�䵽����
                   
                    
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

                    // �������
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
            LCD_ShowString(1, 10, "FR:"); // ʵʱ��ʾ��ǰƵ��
            LCD_ShowNum(1, 13, PWM_Freq, 2);
            LCD_ShowString(2, 1, "TH:");
            LCD_ShowNum(2, 4, Threshold, 3);
            LCD_ShowString(2, 10, "PW:"); // ʵʱ��ʾ��ǰռ�ձ�
            LCD_ShowNum(2, 13, PWM_Duty, 3);
        }
    }
}

// ����ʱ����ж�
void Timer0_Routine() interrupt 1
{
    TL0 = 0x66; TH0 = 0xFC;
    System_Ticks++; 
}