#include <REGX52.H>

sbit XPT2046_CS   = P3^5;
sbit XPT2046_DCLK = P3^6;
sbit XPT2046_DIN  = P3^4;
sbit XPT2046_DOUT = P3^7;

unsigned int XPT2046_ReadAD(unsigned char Command)
{
    unsigned char i;
    unsigned int AD1 = 0;

    XPT2046_DCLK = 0;
    XPT2046_CS = 0;

    // 发送控制字
    for(i=0;i<8;i++)
    {
        XPT2046_DIN = Command & (0x80 >> i);

        XPT2046_DCLK = 1;
        XPT2046_DCLK = 0;
    }

    // 读取12位数据
    for(i=0;i<12;i++)
    {
        AD1 <<= 1;

        XPT2046_DCLK = 1;
        XPT2046_DCLK = 0;

        if(XPT2046_DOUT)
        {
            AD1 |= 0x01;
        }
    }

    XPT2046_CS = 1;

    // 压缩成8位
    AD1 >>= 4;

    return AD1;
}