# **适用偏教学的51单片机入门的小项目**


## 功能
- Uart 串口通信
- 定时器初始化与sys_ms
- LED 非阻塞闪烁
- KEY按键防抖，长按短按识别
- DS18B20温度传感器

## 硬件

- 51 单片机开发板
- UART LoRa 透传模块
- USB-TTL
- DS18B20 温度传感器
- LED / Key

## 命令

| 命令 | 功能 |
|---|---|
| led_on | LED 亮 |
| led_off | LED 灭 |
| led_blink | LED 闪烁 |
| led_stop | 停止闪烁 |
| status | 返回状态 |
| help | 显示帮助 |

## 示例输出

```text
TEMP=25.6
LED=OFF
sys_ms=12345