# 板卡和接线

## GOOUUU ESP32-S3-CAM V1.5

| 外设 | 引脚 |
| --- | --- |
| OV2640 并口 | D0–D7 为 11、9、8、10、12、18、17、16。XCLK 15，PCLK 13，VSYNC 6，HREF 7，SDA 4，SCL 5 |
| INMP441 麦克风 | BCLK 2，WS 1，DATA 42 |
| I²S 扬声器 | BCLK 40，WS 41，DATA 39 |
| 板载 RGB 灯 | 48 |
| UART0 | TX 43，RX 44 |
| 小李 ST7789 屏幕 | MOSI 20，CLK 19，DC 47，RST 21，CS 45，背光 38 |
| 智能音箱外接灯环 | GPIO14，35 颗 WS2812B |
| 智能音箱 433 MHz 窗帘 | 当前接线为 TX21、RX47 |

智能音箱的窗帘引脚 GPIO21 和 GPIO47 同时也是小李屏幕的 RST 和 DC。使用窗帘接线前应断开这两条屏幕信号线。GPIO8 已接摄像头 D2，灯环数据接 GPIO14。 [智能音箱接线图](../firmware/smart-speaker/esp32-direct-breadboard.interactive.svg) · [窗帘接线](../firmware/smart-speaker/RF433_WIRING.md)

小李语音终端的 S3 profile 使用 16 MB Flash 和 OPI PSRAM。智能音箱的 S3 profile 也使用 16 MB Flash，但有自己的分区表和语音模型。换用另一套固件前，按对应的烧录指南备份。

## 小王 Trae ESP32-C3

小李的 C3 profile 使用 8 MB Flash，右侧三个按键共用 GPIO0 的 ADC 输入，从上到下分别是音量加（索引 0）、音量减（索引 1）、对话（索引 2）。智能音箱提供独立的 C3 profile，可接入极米、窗帘和设备管理。 [小李 C3 板卡说明](https://github.com/mnhkahn/xiaoli/tree/de083dccbdd43ea94f62344495ee52fc51e2f38f/xiaozhi-esp32/main/boards/xiaoli-trae-c3)

各固件的模块电路图和对接入口见 [项目索引](../README.md#项目怎么接)。
