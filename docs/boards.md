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
| Mr-li 外接灯环 | GPIO14，35 颗 WS2812B |
| Mr-li 433 MHz 窗帘 | 当前接线为 TX21、RX47 |

Mr-li 的窗帘引脚 GPIO21 和 GPIO47 同时也是小李屏幕的 RST 和 DC。使用窗帘接线前应断开这两条屏幕信号线。GPIO8 已接摄像头 D2，灯环数据接 GPIO14。 [Mr-li 接线图](../firmware/mr-li/esp32-direct-breadboard.interactive.svg) · [窗帘接线](../firmware/mr-li/RF433_WIRING.md)

小李语音终端的 S3 profile 使用 16 MB Flash 和 OPI PSRAM。Mr-li 的 S3 profile 也使用 16 MB Flash，但有自己的分区表和语音模型。换用另一套固件前，按对应的烧录指南备份。

## 小王 Trae ESP32-C3

小李的 C3 profile 使用 8 MB Flash，右侧从上到下为音量加 GPIO0、音量减 GPIO1、对话 GPIO2。Mr-li 提供独立的 C3 profile，可接入极米、窗帘和设备管理。 [小李 C3 板卡说明](https://github.com/mnhkahn/xiaoli/tree/de083dccbdd43ea94f62344495ee52fc51e2f38f/xiaozhi-esp32/main/boards/xiaoli-trae-c3)

## 遥控小车

小车使用自己的 S3 引脚分配。电机、OLED 和循迹模块接线见 [小车接线说明](../firmware/car/docs/WIRING.md)。
