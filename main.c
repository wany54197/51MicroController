#include<reg52.h>
#include <intrins.h>
#define LED_OFF 0
#define LED_ON 1
#define LED_BLINK 2
#define KEY_RELEASED  1
#define KEY_PRESSED   0
volatile unsigned int sys_ms=0;

sbit led=P2^0;
sbit k1=P3^2;
sbit k2=P3^3;
sbit DS18B20_DQ = P3^7;

unsigned int ledlasttime=0;
unsigned char ledmode=LED_OFF;
char barf[20];
unsigned int index=0;

unsigned char k1_state = KEY_RELEASED;
unsigned char k1_last  = KEY_RELEASED;
unsigned int  k1_change_time = 0;

unsigned char k2_state = KEY_RELEASED;
unsigned char k2_last  = KEY_RELEASED;
unsigned int  k2_change_time = 0;

unsigned char k2_down = 0;
unsigned int  k2_hold_time = 0;

int current_temp = 0;
unsigned char temp_state = 0;
unsigned int temp_start_time = 0;
unsigned int temp_period_time = 0;
bit temp_ready = 0;
void UartInit()
{
	SCON=0x50;
	TMOD&=0x0F;
	TMOD|=0x20;
	TH1=0xFD;
	TL1=0xFD;
	TR1=1;
}
void UartSendByte(unsigned char dat)
{
	SBUF=dat;
	while(TI==0);
	TI=0;
}
void UartSendInt(unsigned int num)
{
	char buf[6];
	char i=0;
	if(num==0)
	{
		UartSendByte('0');
		return;
	}
	while(num>0)
	{
		buf[i++]=num%10+'0';
		num/=10;
	}
	while(i>0)
	{
		i--;
		UartSendByte(buf[i]);
	}
}
void UartSendString(char*str)
{
	while(*str!='\0')
	{
		UartSendByte(*str);
		str++;
	}
}
///delay
void delay_10us(unsigned int ten_us)
{
    while(ten_us--);
}
/////ds18b20 ¹Ù·½Çý¶¯ official rule
void ds18b20_reset(void)
{
    DS18B20_DQ = 0;
    delay_10us(75);   
    DS18B20_DQ = 1;
    delay_10us(2);   
}
unsigned char ds18b20_check(void)
{
    unsigned char time_temp = 0;

    while(DS18B20_DQ && time_temp < 20)
    {
        time_temp++;
        delay_10us(1);
    }

    if(time_temp >= 20)
    {
        return 1;     
    }

    time_temp = 0;

    while((!DS18B20_DQ) && time_temp < 20)
    {
        time_temp++;
        delay_10us(1);
    }

    if(time_temp >= 20)
    {
        return 1;
    }

    return 0;         
}
unsigned char ds18b20_init(void)
{
    ds18b20_reset();
    return ds18b20_check(); 
}
void ds18b20_write_byte(unsigned char dat)
{
    unsigned char i;
    unsigned char temp;

    for(i = 0; i < 8; i++)
    {
        temp = dat & 0x01;
        dat >>= 1;

        if(temp)
        {
       
            DS18B20_DQ = 0;
            _nop_();
            _nop_();

            DS18B20_DQ = 1;
            delay_10us(6);
        }
        else
        {
            DS18B20_DQ = 0;
            delay_10us(6);

            DS18B20_DQ = 1;
            _nop_();
            _nop_();
        }
    }
}

unsigned char ds18b20_read_bit(void)
{
    unsigned char dat;

    DS18B20_DQ = 0;
    _nop_();
    _nop_();

    DS18B20_DQ = 1;
    _nop_();
    _nop_();

    if(DS18B20_DQ)
    {
        dat = 1;
    }
    else
    {
        dat = 0;
    }

    delay_10us(5);
    return dat;
}
unsigned char ds18b20_read_byte(void)
{
    unsigned char i;
    unsigned char dat = 0;
    unsigned char temp;

    for(i = 0; i < 8; i++)
    {
        temp = ds18b20_read_bit();
        dat = (temp << 7) | (dat >> 1);
    }

    return dat;
}
void ds18b20_start_convert(void)
{
    ds18b20_init();
    ds18b20_write_byte(0xCC);  
    ds18b20_write_byte(0x44);   
}
int ds18b20_read_temp10(void)
{
    unsigned char low;
    unsigned char high;
    unsigned int raw_u;
    int temp10;
    bit negative = 0;

    ds18b20_init();
    ds18b20_write_byte(0xCC);  
    ds18b20_write_byte(0xBE);   

    low = ds18b20_read_byte();
    high = ds18b20_read_byte();
    raw_u = ((unsigned int)high << 8) | low;

    if(raw_u & 0x8000)
    {
        negative = 1;
        raw_u = (~raw_u) + 1;
    }

    temp10 = (int)((long)raw_u * 10 / 16);

    if(negative)
    {
        temp10 = -temp10;
    }

    return temp10;
}
/////////////sys_ms
void Timer0Init()
{
	TMOD&=0xF0;
	TMOD|=0x01;
	TH0=0xFC;
	TL0=0x66;
	ET0=1;
	EA=1;
	TR0=1;
}
void Time1_ISR() interrupt 1
{
	TH0=0xFC;
	TL0=0x66;
	sys_ms++;
}
///cmd
char MyStringCmp(char*s1,char*s2)
{
	while(*s1!='\0'&&*s2!='\0')
	{
		if(*s1!=*s2)
		{
			return 0;
		}
		s1++;
		s2++;
	}
	if(*s1=='\0'&&*s2=='\0')
	{
		return 1;
	}
	return 0;
}
void CommandProcess(char*cmd)
{
				if(MyStringCmp(cmd,"led_on"))
				{
					UartSendString("OK led_on");
					ledmode=LED_ON;
				}
				else if(MyStringCmp(cmd,"led_off"))
				{
					UartSendString("OK led_off");
					ledmode=LED_OFF;
				}
				else if(MyStringCmp(cmd,"led_blink"))
				{
					UartSendString("OK led_blink");
					ledmode=LED_BLINK;
				}
				else if(MyStringCmp(cmd,"led_stop"))
				{
					UartSendString("OK led_stop");
					ledmode=LED_OFF;
				}
				else if(MyStringCmp(cmd,"status"))
				{
					UartSendString("runing\n");
					UartSendString("sys_ms=");
					UartSendInt(sys_ms);
					UartSendString("\n");
					UartSendString("TEMP=");
					UartSendInt(current_temp / 10);
					UartSendString(".");
					UartSendInt(current_temp % 10);
					UartSendString("\n");
					if(ledmode==LED_BLINK)
					{
						UartSendString("led=blink\n");
					}
					else if(ledmode==LED_ON)
					{
						UartSendString("led_on");
					}
					else if(ledmode==LED_OFF)
					{
						UartSendString("led_off");
					}
				}
				else if(MyStringCmp(cmd,"help"))
				{
					UartSendString("led_on\n");
					UartSendString("led_off\n");
					UartSendString("led_blink\n");
					UartSendString("led_stop\n");
					UartSendString("status\n");					
				}
				else
				{
					UartSendString(cmd);
					UartSendByte(' ');
					UartSendString("ist ein falscher Befehl\n");
					UartSendString("gib help ein um Hilfel zu bekommen \n");
				}
}
////tasks
char UartTask()
{
	char dat;
	if(RI==1)
	{
		dat=SBUF;
		RI=0;
		if(dat=='\r')
		{
		}
		else if(dat!='\n')
		{
			if(index<19)
			{
				barf[index++]=dat;
			}
			else
			{
				index=0;
				barf[index]='\0';
			}
		}
		else
		{
			barf[index]='\0';
			index=0;
			return 1;
		}
	}
	return 0;
}
void LedTask()
{
	if(ledmode==LED_ON)
	{
		led=0;
	}
	else if(ledmode==LED_OFF)
	{
		led=1;
	}
	else if(ledmode==LED_BLINK)
	{
		if (sys_ms-ledlasttime>500)
		{
			led=!led;
			ledlasttime=sys_ms;
		}
	}
}

void KeyTask(void)
{
	unsigned char now1;
	unsigned char now2;
	now1=k1;
	now2=k2;
	if(now1!=k1_last)
	{
		k1_change_time=sys_ms;
		k1_last=now1;
	}
	else
	{
		if(sys_ms-k1_change_time>200)
		{
			if(now1!=k1_state)
			{
				k1_state=now1;
				if(k1_state==KEY_PRESSED)
				{
					UartSendString("ping\n");
				}
			}
		}
	}
	if(now2!=k2_last)
	{
		k2_change_time=sys_ms;
		k2_last=now2;
	}
	if(sys_ms-k2_change_time>200)
	{
		if(now2!=k2_state)
		{
			k2_state=now2;
			if(k2_state==KEY_PRESSED)
			{
				k2_down=1;
				k2_hold_time=sys_ms;
				UartSendString("key2_down");
			}
			else
			{
				k2_down=0;
				UartSendString("key2_up");
			}
		}
	}
	if(k2_down==1)
	{
		if(sys_ms-k2_hold_time>500)
		{
			k2_hold_time=sys_ms;
			UartSendString("key2_hold");
		}
	}
}
void TempTask(void)
{
    if(temp_state == 0)
    {
        if(sys_ms - temp_period_time >= 1000)
        {
            temp_period_time = sys_ms;

            EA = 0;
            ds18b20_start_convert();
            EA = 1;

            temp_start_time = sys_ms;
            temp_state = 1;
        }
    }
    else if(temp_state == 1)
    {
        if(sys_ms - temp_start_time >= 800)
        {
            EA = 0;
            current_temp = ds18b20_read_temp10();
            EA = 1;

            temp_ready = 1;
            temp_state = 0;
        }
    }
}
void main()
{
	UartInit();
	Timer0Init();
	UartSendString("DS18B20 SYS_MS TEST START\r\n");
	while(1)
	{
		TempTask();
		LedTask();
		KeyTask();
		if(UartTask())
		{
			CommandProcess(barf);
		}
	}
}