# 小李摄像头诊断

这套 Arduino 固件用于单独验证 GOOUUU ESP32-S3-CAM 的 OV2640 摄像头。ESP32 自己提供网页和视频流，手机或电脑是 HTTP 客户端。烧录前按 [小李烧录说明](../../xiaozhi/README.md#构建与烧录) 备份设备，诊断结束后可恢复原固件。

## 对接浏览器

1. 通过 USB 给板子供电。电脑或手机加入 `Xiaoli-Camera` 热点，使用固件默认的调试密码 `xiaoli123456`。
2. 打开 `http://192.168.4.1/`，应能看到实时画面，并可调整分辨率、JPEG 画质等。
3. 如需单独核对抓图，执行 `curl --fail -o capture.jpg http://192.168.4.1/capture`，打开下载的 JPEG。

| 请求 | 用途 |
| --- | --- |
| `GET http://192.168.4.1/` | 控制网页 |
| `GET http://192.168.4.1/capture` | 单张 JPEG |
| `GET http://192.168.4.1:81/stream` | MJPEG 连续视频流 |
| `GET http://192.168.4.1/control` | 网页用来调整相机参数的接口 |

视频流端口是 TCP 81。调试接口提供给直接连接热点或同一可信局域网的客户端。

## 电路图

![GOOUUU S3-CAM 到 OV2640 的 FPC 摄像头电路图](diagrams/ov2640-schematic.svg)

使用板上的原装规格相机排线。图中的 GPIO 是固件对应的逻辑信号，插接顺序和供电由开发板的 FPC 与板载电路决定。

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

打开 `xiaoli_camera_webserver.ino` 后上传。

## arduino-cli

从 Toolbox 根目录编译。

```sh
arduino-cli compile \
  --library components/board_profiles \
  --fqbn "esp32:esp32:esp32s3:FlashSize=16M,PSRAM=opi,PartitionScheme=huge_app,USBMode=hwcdc,CDCOnBoot=cdc,UploadMode=default,UploadSpeed=921600" \
  firmware/arduino/xiaoli_camera_webserver
```

烧录时将串口替换成实物的端口。

```sh
arduino-cli upload \
  -p /dev/cu.usbserial-14310 \
  --fqbn "esp32:esp32:esp32s3:FlashSize=16M,PSRAM=opi,PartitionScheme=huge_app,USBMode=hwcdc,CDCOnBoot=cdc,UploadMode=default,UploadSpeed=921600" \
  firmware/arduino/xiaoli_camera_webserver
```

## 接入现有 Wi-Fi

在本地草图中填写 `WIFI_SSID`、`WIFI_PASSWORD` 并重新编译烧录。成功后从 115200 波特率的 USB 串口读取 `STA ready` 后的 IP，手机或电脑在同一局域网把上表的 IP 换成该地址。连不上路由器时，固件会返回热点模式。
