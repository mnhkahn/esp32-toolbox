# ESP32 Toolbox

集中维护小李、智能音箱的 ESP32 固件、板卡引脚、接线和诊断工具。每套固件独立构建，共用的板级定义和协议代码放在 `components/`。

## 项目怎么接

| 项目和操作步骤 | 对接对象 | 电路图 |
| --- | --- | --- |
| [小李语音终端](firmware/xiaozhi/README.md) | C3/S3 连接小李 Go 服务端。OTA 接口给出 WebSocket 配置，语音对话由服务端接 ASR、LLM 和 TTS。 | [Trae C3](firmware/xiaozhi/diagrams/trae-c3-schematic.svg) · [S3-CAM](firmware/xiaozhi/diagrams/s3-cam-schematic.svg) |
| [智能音箱](firmware/smart-speaker/README.md) | Home Assistant 走局域网 HTTP，MCP 客户端可走 USB 适配器。S3 语音由 Mr-li 主机接收录音并运行 ASR 和智能体。 | [麦克风与灯环](firmware/smart-speaker/diagrams/s3-mic-light-schematic.svg) · [433 MHz 收发](firmware/smart-speaker/diagrams/rf433-schematic.svg) |
| [摄像头诊断](firmware/arduino/xiaoli_camera_webserver/README.md) | 手机或电脑通过 Wi-Fi 直连板上的 HTTP/MJPEG 服务。 | [OV2640](firmware/arduino/xiaoli_camera_webserver/diagrams/ov2640-schematic.svg) |
| [I²S 扬声器诊断](firmware/arduino/xiaoli_i2s_speaker_test/README.md) | GPIO 接 I²S 功放和扬声器，电脑通过 USB 查看启动日志。 | [MAX98357A](firmware/arduino/xiaoli_i2s_speaker_test/diagrams/max98357a-schematic.svg) |

## 共用模块

- [板卡配置](components/board_profiles/src/)集中管理 GOOUUU S3-CAM 的摄像头、I²S 和 UART 引脚。 [接线与引脚冲突](docs/boards.md)
- [无线协议](components/rf_protocols/src/)包含 433 MHz 固定码脉宽校验和学习算法，以及极米 BLE 广播的编解码。组件可用普通 C++ 编译和测试。

## 从仓库根目录构建

智能音箱和小李语音终端使用 ESP-IDF 5.5.x。先执行 SDK 的 `export.sh`，再选择目标板。

```sh
firmware/smart-speaker/build.sh c3
firmware/smart-speaker/build.sh s3

git submodule update --init firmware/xiaozhi/xiaoli
python firmware/xiaozhi/build.py c3
python firmware/xiaozhi/build.py s3 --s3-assets \
  ../xiaoli/xiaozhi-esp32/main/boards/bread-compact-wifi-s3cam/assets.bin
```

Arduino 固件的 CLI 命令和依赖在上表各自的说明里。现有主机测试可从仓库根目录运行，无需接板。

```sh
python3 -m venv .venv
.venv/bin/pip install -r firmware/smart-speaker/requirements.txt
PYTHON=.venv/bin/python scripts/check.sh
```

## 来源

- 小李固件通过 Git 子模块固定版本，其 Arduino 诊断程序摘自同一版本。 [xiaoli 的原始版本](https://github.com/mnhkahn/xiaoli/tree/de083dccbdd43ea94f62344495ee52fc51e2f38f)
- 智能音箱的固件、接线、Home Assistant 包和工具源自 Mr-li 原项目中已提交的 `hardware/esp32`。 [mr-li 的原始版本](https://github.com/mnhkahn/mr-li/tree/8e51686552cc2699fa7837f0bdc98f9d6ac42c57/hardware/esp32)

## 许可证

本仓库采用 [Apache License 2.0](LICENSE)。小李子模块及第三方内容遵循各自的许可证和署名。

- I²S 扬声器诊断源自 [Arduino-ESP32 Simple_tone](https://github.com/espressif/arduino-esp32/blob/3.3.8/libraries/ESP_I2S/examples/Simple_tone/Simple_tone.ino)，沿用 [LGPL 2.1](licenses/Arduino-ESP32-LGPL-2.1.md)。
