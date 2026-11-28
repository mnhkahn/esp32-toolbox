# 小李 I²S 扬声器诊断

ESP32-S3 通过 I²S 把测试音送给 MAX98357A 功放，功放再驱动扬声器。电脑通过 USB 查看启动和引脚日志，声音由外接扬声器发出。烧录前按 [小李烧录说明](../../xiaozhi/README.md#构建与烧录) 备份设备，诊断结束后可恢复原固件。

## 对接功放和串口

1. 断电按下图接线。ESP32 的 GPIO40、41、39 分别接功放的 BCLK、LRCLK/WS、DIN，功放与 ESP32 共地。
2. 扬声器两根线接功放的 `SPK+` 与 `SPK−`，两个输出端均保持浮地。功放用符合模块规格的 5 V 供电并保持使能。 [MAX98357A 数据手册](https://www.analog.com/en/products/max98357a.html)
3. 烧录后用 USB 串口监视器查看，波特率为 115200。看到 `I2S started` 后，扬声器应持续发出 440 Hz 测试音。串口成功但无声时，检查供电、功放使能、扬声器和三根 I²S 线。

## 电路图

![ESP32-S3 连接 MAX98357A 与扬声器的电路图](diagrams/max98357a-schematic.svg)

## Arduino IDE

先把 `components/board_profiles` 安装为本地 Arduino 库，再按下面的设置编译和烧录。

- Board: `ESP32S3 Dev Module`
- USB Mode: `Hardware CDC and JTAG`
- USB CDC On Boot: `Enabled`
- Upload Mode: `UART0 / Hardware CDC`
- Flash Size: `16MB`
- PSRAM: `OPI PSRAM`
- Partition Scheme: `Huge APP (3MB No OTA/1MB SPIFFS)`
- Upload Speed: `921600`

Open `xiaoli_i2s_speaker_test.ino`, then upload.

## arduino-cli

从 Toolbox 根目录编译。

```sh
arduino-cli compile \
  --library components/board_profiles \
  --fqbn "esp32:esp32:esp32s3:FlashSize=16M,PSRAM=opi,PartitionScheme=huge_app,USBMode=hwcdc,CDCOnBoot=cdc,UploadMode=default,UploadSpeed=921600" \
  firmware/arduino/xiaoli_i2s_speaker_test
```

烧录时将串口替换成实物的端口。

```sh
arduino-cli upload \
  -p /dev/cu.usbserial-14310 \
  --fqbn "esp32:esp32:esp32s3:FlashSize=16M,PSRAM=opi,PartitionScheme=huge_app,USBMode=hwcdc,CDCOnBoot=cdc,UploadMode=default,UploadSpeed=921600" \
  firmware/arduino/xiaoli_i2s_speaker_test
```
