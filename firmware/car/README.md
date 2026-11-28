# ESP32-S3 遥控小车

Arduino 固件通过 Wi-Fi 热点或 BLE 接收遥控指令，支持 L298N 双路电机驱动、TCRT5000 五路循迹、路线记忆和 OLED 仪表盘。

- [当前接线](docs/WIRING.md)
- [Wi-Fi 和 BLE 遥控方式](docs/APP_GUIDE.md)
- [浏览器 BLE 控制器](controller/index.html)
- [原项目](https://github.com/mnhkahn/car)

从本仓库根目录编译。使用 Arduino ESP32 core 3.3.8，并安装 OLED 和 RGB 灯库。

```sh
arduino-cli core install esp32:esp32@3.3.8
arduino-cli lib install 'Adafruit GFX Library' 'Adafruit SH110X' 'Adafruit NeoPixel'
arduino-cli compile --library components/board_profiles --fqbn esp32:esp32:esp32s3 firmware/car/firmware/car_ble_remote
```

同样可以编译 `firmware/car/firmware/i2c_scanner` 或 `firmware/car/firmware/tcrt5000_test`，分别检查 OLED 的 I²C 地址与循迹输入。烧录前，按板子的实际 Flash、USB 设置及串口调整 FQBN 和上传选项。Wi-Fi 热点名称和初始密码定义在 `firmware/car_ble_remote/wifi_control_config.h`。
