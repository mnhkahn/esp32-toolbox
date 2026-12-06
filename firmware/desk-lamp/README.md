# ESP32 智能台灯

ESP32-S3 通过 GPIO14 控制 WS2812B 灯环，支持阅读照明、氛围灯效、音乐律动和定时场景。
可接 INMP441 麦克风做本地唤醒和录音，语音转写、智能体和声音播放由 Mr-li 主机负责。
固件还支持极米 NEW Z6X 蓝牙开机、433 MHz 固定码窗帘，以及 Home Assistant 局域网 HTTP 和 USB MCP 接入。 [窗帘协议与接线](RF433.md)

## 从原 Mr-li 接入

本目录集中维护 ESP32 固件、烧录和配网脚本、接线图及 Home Assistant 包。[Mr-li 主机项目](https://github.com/mnhkahn/mr-li) 继续通过局域网 HTTP 调用已烧录的板子。Toolbox 安装在需要构建、配网或使用 USB MCP 的机器上即可。

**已有设备沿用原配置。** 同一块板保留原网络地址和 token 时，Mr-li 和 Home Assistant 继续使用原来的 HTTP 配置。更新固件时选择原来的 C3/S3 profile，保留 NVS；这一区域保存 Wi-Fi、HTTP token 和遥控学习数据。

- **Mr-li 语音**继续将主机项目 `.env` 的 `MR_LI_VOICE_ESP32_CONFIG` 指向现有的 `connection.json`。原来的 `hardware/esp32/.local/connection.json` 可以留在原位。新配置可保存在 Mr-li 主机的 `.data/esp32/connection.json`。在 Mr-li 根目录运行 `scripts/run.sh voice-check` 预检。
- **Home Assistant**沿用已安装的 package 和 `secrets.yaml`。设备地址变更时更新所用 URL。 [HTTP 与 Home Assistant 配置](#wi-fi-与-home-assistant-接入)
- **USB MCP**从 Toolbox 的 `firmware/desk-lamp` 安装 Python 依赖，把客户端配置指向这里的 `mcp_bridge.py`，并继续使用设备的串口。切换前退出持有串口的进程。 [MCP 配置](#mcp-接入)

如需重新配网，从 Toolbox 的 `firmware/desk-lamp` 目录运行下例。把 `--connection-file` 指向现有连接文件，脚本会沿用已有 token 并更新设备地址。

```sh
.venv/bin/python configure_wifi.py \
  --port /dev/cu.usbmodem实际编号 \
  --ssid '你的 2.4 GHz Wi-Fi' \
  --connection-file /path/to/mr-li/hardware/esp32/.local/connection.json
```

## 对接对象与验收

| 用途 | 对端和协议 | 接好后检查 |
| --- | --- | --- |
| 极米、窗帘、灯环 | Home Assistant 或其他局域网客户端 → ESP32 的 HTTP API，使用 `Authorization: Bearer <api_token>`。板上经 BLE 唤醒极米、经 433 MHz 模块控制窗帘。 | 先确认 `GET /api/status` 返回设备状态，再核对对应设备动作。极米返回 `accepted` 只说明板子接到请求。 |
| USB 调试和 MCP | MCP 客户端 → 本机 `mcp_bridge.py`（stdio MCP）→ ESP32（USB 串口逐行 JSON）。 | 客户端加载 `self.hardware.command` 后，先调用 `network.status` 或 `xgimi.status`。 [MCP 配置](#mcp-接入) |
| S3 语音 | [Mr-li 主机服务](https://github.com/mnhkahn/mr-li) → ESP32 的 `/api/voice/*`。S3 识别唤醒词并录音；主机提供提示音、语音转写和智能体。 | 主机先运行 `scripts/run.sh voice-check`。唤醒后观察板载灯、主机提示音和一条成功转写。 [语音接入](#esp32-s3-本地语音唤醒) |

要接入 HTTP 或语音，先用 USB 执行 [配网](#wi-fi-与-home-assistant-接入)。`configure_wifi.py` 会保存 `.local/connection.json`（`base_url`、`api_token`、`last_ip`）和 Home Assistant 用的 `.local/ha-secrets.yaml`。主机与板子需要在互通的局域网。只走 USB MCP 时可跳过 Wi-Fi 配网。

## 电路图

![台灯总接线图，完整 USB-C 线直插 ESP32 TTL 口供电，独立 USB 给灯环供电，黑线连接两路 GND](esp32-direct-breadboard.interactive.svg)

**双 USB 独立供电与共地设计（实测稳定版）**：
- **ESP32-S3-CAM 供电**：用一根**完整 USB-C 数据线（0.5–1m、2A/3A）**直接插在板载右侧 **TTL USB 口**供电，不再使用 HW-131 或拆线接 `5V` 针（避免压降导致 Wi-Fi 上电触发 `BROWNOUT` 欠压复位）。ESP32 的 `5V` 针仅向外给低功耗的 FS1000A 发射板 `VCC` 供电。
- **灯环独立供电**：灯环 USB 电源的红线（`5V`）**只接灯环 `5V`**，严禁与 ESP32 的 `5V` 针相连，保证灯环满亮与变色稳定。
- **面包板共地接法**：用面包板同一条负极轨（`-` 轨）作为公共地。灯环 `GND` 与灯环 USB 负极（棕线）**紧挨着插在同一负极轨**，让灯环大电流就近回流；ESP32 的 `GND`、麦克风 `GND`/`L/R`、射频收发板 `GND` 也全部接到这条公共地轨上。

USB 口朝下时，左排相邻三针从上到下为 G12（发射 DATA）、G13（接收 DATA）、G14（灯环 DIN）。接收板从 ESP32 的 3V3 取电。[收发接线和验证](RF433_WIRING.md)

灯环和麦克风为 S3 的可选外设，极米唤醒使用板载 BLE。C3 可以发射已准备好的兼容固定码，板上射频学习使用 S3 的 RMT DMA。[麦克风与灯环电平适配图](diagrams/s3-mic-light-schematic.svg) · [备选：接收板按额定 5 V 供电的电平适配图](diagrams/rf433-schematic.svg)

## ESP32-S3 启动诊断灯

USB 口朝下，看两颗细长指示灯右边的**方形 RGB 灯**（GPIO48）。用面包板供电时也可以直接看灯。

| 方灯颜色 | 当前状态 |
| --- | --- |
| 紫色 | 已进入台灯程序，正在初始化。每次启动都会显示；反复从黄色或青色回到紫色表示板子重新启动。 |
| 黄色 | 正在启动网络或等待 Wi-Fi 分配 IP。运行中断线也会回到黄色。 |
| 熄灭 | Wi-Fi 已取得 IP，本机 HTTP 服务已启动，一切正常。 |
| 红色 | 缺少网络配置，或网络服务初始化失败。 |
| 蓝色 / 绿色 | 已识别唤醒词、等待主机 / 正在录音。语音提示结束后恢复当前网络颜色。 |

从断电重新上电开始观察。如果方灯一直不亮，仅凭灯无法区分程序尚未运行和 RGB 灯本身未点亮。

### 供电排查实测

前三组测试接了麦克风，最后一组也断开了麦克风。灯环和射频模块全程断开。每次切换都先断电，ESP32 每次只接一路电源。

| 供电路径 | 方灯和联网结果 |
| --- | --- |
| 电脑 → 完整 USB 数据线 → 板上右侧 TTL 口 | 启动后方灯稳定青蓝，串口和 Wi-Fi 均能读到设备状态。 |
| 小米充电器 → 同一根完整数据线 → TTL 口 | `./lightctl status` 通过 Wi-Fi 成功返回。 |
| 小米充电器 → 拆线 USB → ESP32 的 `5V` 和 `GND` 针所在排 | 绕过纵向电源轨后仍见方灯绿紫交替，查询 Wi-Fi 状态无回应。 |
| 同上，另断开麦克风全部连线 | 方灯仍然交替闪烁，`./lightctl status` 仍未收到回应。 |

TTL 供电和拆线直供时，指针表在板上 `5V` 与 `GND` 两针之间均读到约 5 V。拆线直供、方灯交替闪烁时，板上 `3V3` 对 `GND` 读到约 3.3 V。早先换接点前曾读到约 2.4 V。这些稳态读数无法排除短时跌压，是否发生复位以及闪烁原因仍待确认。

## ESP32-S3 本地语音唤醒

S3-CAM 的 INMP441 麦克风沿用 GPIO1（WS）、GPIO2（SCK）、GPIO42（SD）、3V3 和 GND。
构建时将支持“小李”唤醒的中文 MultiNet 模型打包到独立的 `model` 分区；首次升级须同时写入
应用、分区表和模型。旧 S3 构建目录里的生成配置应移走后重新构建，以载入新的分区和 PSRAM 默认值。
已保存的 Wi-Fi 和设备配对仍使用同一 NVS 分区。

在 Mr-li 主机将 `MR_LI_VOICE_ESP32_CONFIG` 设为该设备现有 `connection.json` 的绝对路径。新配网默认生成在本固件目录的 `.local/` 下。
在 Mr-li 主机项目运行 `scripts/run.sh voice-check`，然后重启已有的 Mr-li bridge。说“你好，小李”或“小李”，
等主机用坐姿播报的音色说“我在，请说”，再说指令。板上只在主机确认提示播放完毕后录这一轮，
最多约 8 秒，检测到讲话后持续安静约 600 毫秒即可结束，静音不会生成录音。主机在家中局域网凭现有设备令牌
读取该段音频，本地 ASR 转成文本。录音约 30 秒过期，每轮都需要重新唤醒。
板载灯蓝色表示已识别唤醒词、正在等主机提示，绿色表示正在录音，结束后恢复网络状态色。

主机通过认证的 `GET /api/voice/status` 订阅局域网 UDP 提示。板子识别“你好小李”或录音结束时立即通知主机，主机再查询状态，核对 `boot_id` 和 `pending_wake`。提示丢失或使用旧固件时，主机会按 400 毫秒的周期查询。唤醒和录音均直连主机，Home Assistant 离线时仍可对话。提示音播完后，向
`POST /api/voice/listen` 发送 `{"boot_id": 当前启动编号, "wake": pending_wake}`。
板子更新 `recording_wake` 后，主机读取 `GET /api/voice/recording.wav`，按
`X-Mr-Li-Wake: <boot_id>-<wake>` 核对是本轮 WAV，再交给 ASR。三个接口使用配网时生成的 Bearer token。

模型也可以通过内置工具 `teacher_ask_user_question` 提问。主机说完问题后，请等灯变绿就直接回答，无需再次唤醒。此路径需要支持 `on_demand_capture` 的固件。主机使用认证的 `POST /api/voice/listen`，带当前 `boot_id` 和 `wake: 0`。固件返回本次 `capture` 编号，主机只读取编号相符的录音。

## GPIO14 灯环（ESP32-S3）

使用 35 颗 WS2812B，默认色序为 GRB。固件上电会发送熄灯帧，不控制供电继电器。
实物灯珠数不同时，修改 `main/light_ring.cc` 中的 `kLedCount` 后重新构建。
GOOUUU ESP32-S3-CAM V1.5 的 G12 和 G13 同时连到摄像头的数据和像素时钟。按总图接射频模块前，先断开 USB 和外接电源，再拔下摄像头排线。[板卡针脚图](https://github.com/profharris/GOOUUU_ESP32-S3-CAM)

按上方总图接好公共地后，GPIO14 经 74HC04 两级反相（`GPIO14 → A1`，`B1 ↔ A2` 短接，`B2 → 灯环 DIN`；模块 `VCC` 接灯环独立 5V、`GND` 接公共地，未用输入 `A3–A6` 全部接 `GND`）将 3.3 V 信号抬升至 5 V 驱动灯环；GPIO12 直连发射板 `DATA`，`ANT` 接约 17.3 cm 导线。
麦克风从 ESP32 的 `3V3` 取电。

图中两条射频信号线都接到 ESP32 的 G14 所在排。发射方向为 `GPIO12 → FS1000A DATA`。
接收板用于学习遥控码。
接收板的 `DATA → GPIO13`、`VCC → ESP32 的 3V3`、`GND → 公共地`。两块射频板各接自己的天线。
标称 5 V 的接收板在 3.3 V 下可能灵敏度不足或收不到信号。DATA 直连 GPIO13 时，接收板 VCC 不能改接 5 V。[接收板三线试接说明](RF433_WIRING.md)

GPIO14 直连用于调试。灯环用 5 V 供电时，可在
GPIO14 和 `DIN` 之间使用 74AHCT125 转换数据电平。 [独立供电接线参考](https://learn.adafruit.com/adafruit-neopixel-uberguide/basic-connections) · [WS2812B 数据手册](https://cdn-shop.adafruit.com/datasheets/WS2812B.pdf)

[下载交互 SVG](esp32-direct-breadboard.interactive.svg) · [下载 Fritzing 源文件](esp32-direct-breadboard.fzz) · [编辑和导出接线图](#编辑和导出接线图)

下载 SVG 后用 Chrome 单独打开。点导线或端子会高亮相连线路并显示端点，点空白或按 `Esc` 清除。

灯环采用 [ESP-IDF LED Strip RMT 驱动](https://components.espressif.com/components/espressif/led_strip/versions/3.0.3/examples/led_strip_rmt_ws2812)，
流动彩虹沿用 [ESP-IDF 的三通道相位动画](https://github.com/espressif/esp-idf/tree/release/v5.5/examples/peripherals/rmt/led_strip_simple_encoder)。
音乐律动使用 [ESP-DSP FFT](https://components.espressif.com/components/espressif/esp-dsp/versions/1.7.0/examples/fft)
把板上麦克风采到的声音映射为七个频段的彩色灯条。麦克风采样和语音唤醒共用，频谱计算在灯环任务执行。

### 终端切换灯光模式

从仓库根目录运行下面的命令，即可切换到暖黄夜灯。

```sh
./firmware/desk-lamp/lightctl 2
```

如果终端已在本 README 所在的 `firmware/desk-lamp/` 目录，可直接使用表中的命令。

| 模式 | 效果 | 终端命令 |
|---|---|---|
| `0` | 整圈熄灯，上电默认 | `./lightctl 0` |
| `1` | 满亮白光台灯 | `./lightctl 1` |
| `2` | 35 颗灯珠低亮暖黄 | `./lightctl 2` |
| `3` | 流动彩虹 | `./lightctl 3` |
| `4` | 彩虹闪烁，每 250 ms 亮灭交替 | `./lightctl 4` |
| `5` | 麦克风音乐律动，灯环随低频到高频的强度变化 | `./lightctl 5` |
| `6` | 阅读灯，常亮的中等亮度暖白光 | `./lightctl 6` |
| `7` | 暖色呼吸，每 6 秒由暗到亮再回落 | `./lightctl 7` |
| `8` | 蓝色彗星绕环移动，带渐暗拖尾 | `./lightctl 8` |
| `9` | 日出，10 分钟从暗红渐亮到阅读灯，然后保持阅读模式 | `./lightctl 9` |
| `10` | 睡眠，柔和的琥珀光在 15 分钟内渐暗，然后关灯 | `./lightctl 10` |
| `11` | 番茄钟，25 分钟专注用暖色倒计时，随后 5 分钟休息用绿色倒计时，每个阶段从满环逐颗熄灭，一轮结束关灯 | `./lightctl 11` |

从本目录运行 `./lightctl focus` 开始一轮番茄钟，`./lightctl sleep` 开始睡眠渐暗，
`./lightctl off` 立即关灯。也可以直接传模式编号。运行 `./lightctl --help` 查看全部名称。
命令读取本目录的 `.local/connection.json`。计时从收到命令开始，在 ESP32 本地执行。
切换模式会取消上一轮计时，重选同一模式会从头开始，断电重启后回到关灯。

### Home Assistant 自动发现与语音控制

ESP32-S3 通过 MQTT Discovery 注册四个设备。标识由板子的 Wi-Fi MAC 派生，重连及 Home Assistant 上线时会重新发布。板子掉线后，四个设备的实体都会标记为不可用。

| HA 设备 | 实体及行为 |
| --- | --- |
| 台灯 | 灯实体支持开关和 11 种灯效，另有“阅读模式”和“音乐律动”场景。普通开灯进入阅读模式。 |
| 窗帘 | 窗帘实体支持打开、关闭和停止。学习三个按键并启用发射后可用。单向射频遥控无法回读帘布位置。 |
| 投影开机 | 按钮发送已配置的极米蓝牙开机信号。 |
| 麦克风 | 传感器显示收音状态，事件实体报告“你好小李”唤醒。语音和录音通过板子与 Mr-li 主机之间的局域网连接传输。 |

先为 Home Assistant 配置 [MQTT 集成](https://www.home-assistant.io/integrations/mqtt/)，启用默认发现前缀 `homeassistant`。给已配网、已升级固件的板子通过 USB 设置同一 broker 的连接信息。以下命令在本目录运行，将地址、串口和账户替换为实际值。密码在终端提示时输入。

```sh
.venv/bin/python configure_mqtt.py --port /dev/cu.usbmodemXXXX --broker mqtt://homeassistant.local:1883 --username desk-lamp
```

板子自动重启并发布实体。账户需要订阅 `homeassistant/status` 及 `mrli/desk_lamp_<MAC>/` 下的 `set`、`curtain/set`、`projector/set`，并可写本板的状态、可用性、麦克风事件及 `homeassistant/<类型>/desk_lamp_<MAC>/+/config` 发现主题。支持使用公共受信 CA 证书的 `mqtts://` 服务。首次在 HA 的“设置 → 语音助手 → 公开”里公开台灯和场景，给两个场景分别设置“阅读模式”“音乐律动”别名。中文 Assist 可用“打开台灯”“关闭台灯”“打开阅读模式”“打开音乐律动”。Mr-li 可以通过同一盏灯的 `effect_list` 执行“把台灯切到音乐律动”。

已有的 [HTTP 控灯脚本](home-assistant/mr_li_light.yaml) 可继续使用，MQTT 自动发现可独立工作。两种控制方式共用灯环的实际状态。

### 局域网与串口接口

通过板子的局域网 HTTP 接口查询 `GET /api/light/status`，或向 `POST /api/light/mode`
发送 JSON，例如 `{"mode":2}`。两者沿用 `Authorization: Bearer <api_token>`。
若红绿看起来对调，可以测试 `{"mode":2,"color_order":"RGB"}`。色序会保存到板上，
支持 RGB 三个通道的六种排列。也可以通过 USB 串口逐行发送：

```json
{"id":"light-status","method":"light.status"}
{"id":"light-warm","method":"light.set_mode","params":{"mode":2}}
```

通过 `/api/status` 的 `light` 字段也可读取灯环状态。`frames_sent` 记录发帧次数，
`color_order` 显示当前色序，`music_windows` 记录已经处理的音频窗口数。
若已有窗帘配置占用 GPIO14，将窗帘改接其他引脚并重启后再用灯环。

### 终端控制窗帘

从仓库根目录查询窗帘控制器状态：

```sh
./firmware/desk-lamp/lightctl curtain status
```

在 `firmware/desk-lamp/` 目录下可使用以下命令。脚本沿用灯环的 `.local/connection.json`。

| 操作 | 终端命令 |
|---|---|
| 查看控制器配置、最近动作和错误 | `./lightctl curtain status` |
| 上升（遥控器上键） | `./lightctl curtain up` |
| 下降（遥控器下键） | `./lightctl curtain down` |
| 停止 | `./lightctl curtain stop` |

升、降、停使用已保存的遥控码，首次使用前需配置并启用发射。动作请求返回 `accepted` 表示控制器已受理，实际位置需现场确认。[窗帘学习与启用说明](RF433.md)

### 编辑和导出接线图

`esp32-direct-breadboard.fzz` 保存元件和接线，已打包自定义元件。
`esp32-direct-breadboard.interactive.svg` 用于 README 预览和浏览器交互。接线修改后，把这两个文件一起同步。

1. **改元件或接线**时，在 [Fritzing 桌面版](https://fritzing.org/download/) 打开 `.fzz`，编辑后保存。
2. **只预览或导出**时，把 `.fzz` 拖到 [fritzing-render 网页的 Sketches](https://leonfedotov.github.io/fritzing-render/)，
   选择 **Breadboard** 或 **Schematic**，然后下载 SVG 或 PNG。
3. **更新交互 SVG** 时，在本固件目录运行下面的命令。可加 `--base-svg` 复用同一草图导出并整理过标题、图例和接线备注的底图。

```sh
cyeam wiring render esp32-direct-breadboard.fzz -o esp32-direct-breadboard.interactive.svg
```

装有 Docker 时，可以在本固件目录用下面的命令生成面包板预览。

```sh
docker run --rm -v "$PWD:/work" ghcr.io/leonfedotov/fritzing-render \
  render esp32-direct-breadboard.fzz --view breadboard -o esp32-direct-breadboard.preview.svg
```

## 构建与烧录

使用 ESP-IDF 5.5.x，先在当前终端运行所安装 SDK 的 `export.sh`。
本工程不捆绑 SDK，也不依赖 `xiaoli` 目录。

```sh
./build.sh c3
./build.sh s3
# 确认设备型号后，选择对应版本，指定实际串口：
./build.sh c3 flash /dev/cu.usbmodem实际编号
```

构建结果为 `build/c3/mr_li_hardware.bin` 或 `build/s3/mr_li_hardware.bin`。
烧录命令使用 ESP-IDF 生成的分区、bootloader 和应用地址。

C3 使用原生 USB Serial/JTAG。GOOUUU S3-CAM 的原生 USB 口和 UART 烧录口都支持同一套
JSON 命令。UART0 使用 115200 8N1，GPIO43/44 分别为 TX/RX。两种串口的响应都返回命令发出的端口。

这是替换原固件的独立程序，不是给小智加插件。首次烧录前请备份原固件；
新项目使用 ESP-IDF 的单应用分区表，可能与设备上的旧分区不同。
后续普通重启和保留 NVS 的升级会保留学习数据；擦除 flash 会删除它。

## Wi-Fi 与 Home Assistant 接入

ESP32 使用 2.4 GHz Wi-Fi，首次配网通过 USB；配好后 USB 只需供电，Mac 和
MCP 适配器不必运行。板子仍应放在投影附近。无需 MQTT broker 或 ESPHome。

安装下节的 Python 依赖后，可以尝试复用原固件保存在 `wifi` NVS 命名空间中的
凭据（凭据只在板内复制，不返回给电脑）：

```sh
.venv/bin/python configure_wifi.py --port /dev/cu.usbmodem实际编号 --use-saved-wifi
```

添加一个 2.4 GHz Wi-Fi 时，在终端隐藏输入密码：

```sh
.venv/bin/python configure_wifi.py --port /dev/cu.usbserial实际编号 --ssid '另一个路由器的网络名'
```

板上 NVS 最多保存 8 个网络，升级会沿用原来已配置的 Wi-Fi。不同 SSID 按添加次序保存，
重复添加同一 SSID 会更新该网络的密码。启动先尝试第一个网络，未连通时约每 10 秒尝试下一个。
如果要从文件导入，可在仓库根目录的 `.data/esp32-wifi.json` 保存含 `ssid` 和 `password` 的 JSON，
权限设为 `600`，通过 `--credentials-file /绝对路径/.data/esp32-wifi.json` 导入。该目录由 Git 忽略。
隐藏输入模式直接把密码写入 ESP32 的 NVS。脚本复用已有 API 令牌、重启板子并等待联网。
`network.configure` 本身只保存，调用 `network.restart` 后新配置才生效。
`network.status` 的 Wi-Fi 字段包括当前 SSID 和已保存的 `saved_ssids`。
可经 USB 发送 `network.forget`，参数为 `{"ssid":"要删除的网络名"}`，重启后生效。

脚本生成 `.local/connection.json` 与 `.local/ha-secrets.yaml`（权限 600，Git
忽略）。在 HA 配置中启用 `homeassistant.packages: !include_dir_named packages`，
复制 [HA package](home-assistant/mr_li_esp32.yaml) 到 `packages/`，将生成的
三个 secret 合并到 HA 的 `secrets.yaml`，检查配置后重启 HA。接入窗帘时再复制
[窗帘 package](home-assistant/mr_li_curtain.yaml) 并按 [RF433.md](RF433.md) 增加
`mr_li_rf_command_url_template`。
不要覆盖现有的配置或 secrets 文件。

HA 提供 `script.mr_li_xgimi_power_on`、名为“极米蓝牙开机”的按钮和控制器状态
传感器。脚本可由自动化调用；语音识别和打开投影内 APP 属于另一条控制链路，
此处没有配置语音助手。

网络 API 均要求 `Authorization: Bearer <api_token>`。可在固件目录使用生成的连接文件验证 HTTP，命令仅打印设备状态。

```sh
.venv/bin/python - <<'PYTHON'
import json
from pathlib import Path
from urllib.request import ProxyHandler, Request, build_opener

config = json.loads(Path(".local/connection.json").read_text())
request = Request(config["base_url"].rstrip("/") + "/api/status", headers={
    "Authorization": "Bearer " + config["api_token"],
})
with build_opener(ProxyHandler({})).open(request, timeout=5) as response:
    print(response.read().decode())
PYTHON
```

| 请求 | 行为 |
|---|---|
| `GET /api/status` | 返回 network、xgimi、curtain 状态，S3 另含 light 状态 |
| `POST /api/xgimi/power_on`（空 body） | 202 + accepted，异步发送；忙碌时 409 |

极米学习和配网仍仅通过 USB。窗帘已增加认证 HTTP 学习、启用及升/降/停接口，
见 [RF433.md](RF433.md)；实物接线见 [RF433_WIRING.md](RF433_WIRING.md)。mDNS 主机名由芯片 MAC
后六位生成，形如 `mr-li-esp32-a1b2c3.local`。macOS 上的 Home Assistant 如遇
`.local` 解析不稳定，可使用仓库中的 `home-assistant/custom_components/mr_li_esp32_lan`。

1. 将该目录复制到 HA 配置目录下的 `custom_components/`，并在
   `configuration.yaml` 的顶层添加 `mr_li_esp32_lan: {mac: "板子的完整 Wi-Fi MAC"}`。
2. 在 `secrets.yaml` 中把 `mr_li_esp32_status_url`、`mr_li_esp32_wake_url` 和
   `mr_li_rf_command_url_template` 的主机部分改为 `127.0.0.1:18320`，保留原路径和 Authorization。
3. 检查配置并重启 HA。组件随 HA 启动，通过默认网络接口的 ARP 表定位板子，并用认证状态接口核对设备名。
   若当前地址不可用，在最多 1024 个地址的同一 IPv4 子网内触发 ARP 重新发现。
HTTP 接口用于可信家庭局域网，令牌通过 HTTP 传输，不应映射到公网。
已启用 Wi-Fi/BLE 共存；上电先初始化蓝牙控制器但不发送开机广播，再连接 Wi-Fi，
配网轮询保持 USB 串口连接，避免反复打开串口影响启动。
学习数据独立保存在
`xgimi_wake` NVS 命名空间，配网不会覆盖它。

## MCP 接入

在 Mac mini 上为适配器准备独立 Python 环境：

```sh
python3 -m venv .venv
.venv/bin/pip install -r requirements.txt
.venv/bin/python mcp_bridge.py --port /dev/cu.usbmodem实际编号
```

最后一条启动 stdio MCP 服务，应由 MCP 客户端启动，不需要单独常驻守护进程。
例如 OpenCode 的本地 MCP 配置（替换路径和串口）：

```json
{
  "mcp": {
    "esp32_hardware": {
      "type": "local",
      "command": [
        "/绝对路径/esp32-toolbox/firmware/desk-lamp/.venv/bin/python",
        "/绝对路径/esp32-toolbox/firmware/desk-lamp/mcp_bridge.py",
        "--port", "/dev/cu.usbmodem实际编号"
      ],
      "disabled": false
    }
  }
}
```

无需启动 mr-li 桥接服务才能使用这个 MCP。工具名称保留为：

| 工具 | 参数 | 用途 |
|---|---|---|
| `self.xgimi.status` | `{}` | 查看配置和后台操作状态 |
| `self.xgimi.learn` | `{}` | 扫描原遥控器开机广播，最长 20 秒并保存 |
| `self.xgimi.power_on` | `{}` | 发送保存的蓝牙唤醒信号约 3 秒 |
| `self.xgimi.configure` | `{"token":"自己的十六进制数据"}` | 手工保存已抓取的唤醒数据 |
| `self.hardware.command` | `{"method":"light.set_mode","params":{"mode":2}}` | 透传固件的灯环、网络、语音、窗帘和投影 JSON 命令 |

通过 MCP 调用 `network.status` 可查看 Wi-Fi 状态。配置密码使用终端中的 `configure_wifi.py`。

学习步骤：投影接电但关机、ESP32 靠近原装遥控器；调用 `learn` 后查询
`status`，等 `initializing` 变成 `learning` 再按原遥控器电源键。
`learned` 表示已保存。遥控器可能同时把投影打开，这是正常的。
不要同时按其他极米遥控器，以免学习错设备。

手工配置接受 15 或 16 字节数据（30/32 个十六进制字符），不含厂商编号
`4600`。不内置网上其他投影的 token；16 字节格式在唤醒前递增并保存首字节
计数器，15 字节格式保留完整地址。

学习、开机均异步返回。`accepted` 表示任务已接收；`transmitted` 表示广播
按时结束，**不表示投影已经开机**，`physical_effect_confirmed` 始终为 false。
需现场确认或另查投影网络状态。串口断连/超时不自动重发命令，以免重复操作。
同一个 USB 设备同时只允许一个 MCP 进程控制；`tools/list` 不要求设备在线。

## 串口协议与测试

USB 上发送一行 JSON（不是 MCP）：

```json
{"id":"唯一编号","method":"xgimi.status","params":{}}
```

设备返回 `MRLI_HW_RESULT ` 前缀加一行 JSON，含相同 `id`、`result` 或
`error`。适配器处理启动日志、分段消息和旧响应；stdout 只输出 MCP JSON-RPC。

```sh
python3 -m unittest discover -s tests -v
c++ -std=c++17 -Wall -Wextra -Werror -fsanitize=address,undefined \
  -I ../../components/rf_protocols/src tests/xgimi_wake_protocol_test.cc -o /tmp/mrli-xgimi-test
/tmp/mrli-xgimi-test
```

软件检查不代替 USB 设备实测、遥控器学习和实际开机验证。
协议参考：[XGIMI 唤醒研究](https://github.com/manymuch/Xgimi-4-Home-Assistant/issues/38)。

## 原 Mr-li 项目的设备验证

2026-11-20 已在一块 ESP32-S3（16 MB Flash、8 MB PSRAM）上完成：
原 Flash 完整备份、烧录与镜像校验、真实 USB/stdio MCP 通信、极米原装
遥控器信号学习和 NVS 保存、通过 `self.xgimi.power_on` 发射。投影接回电源
后，用户现场确认蓝牙开机成功。固件的 `physical_effect_confirmed` 仍保持
false；人工验证记录不等于固件具有电机/投影状态传感能力。

本机接入配置保存在 `.data/esp32-hardware-mcp.json`（相对 mr-li 根目录），
原 Flash 备份及验证记录位于 `artifacts/esp32-backups/`，均不提交到 Git。
这些配置已准备好，尚未自动修改其他 MCP 客户端配置。
433 MHz 已继续实现接收学习与控制；固件已烧录到当前 S3，真实遥控码和电机动作需接线后验证。

2026-11-20 Wi-Fi/HA 接入验证：S3 固件烧录并校验，重启后自动加入家中
2.4 GHz Wi-Fi，NVS 学习数据保留；上电初始化蓝牙但不发送唤醒广播。
HA package 已部署到 Mac mini，配置检查通过，极米投影面板已增加“蓝牙开机”
按钮和控制器状态。HA 按钮调用已观察到 ESP32 蓝牙任务进入发送并完成；
缺失/错误 Bearer token 返回 401。投影本轮保持开机，没有执行关机后再开机测试。

接收学习固件支持将 S3 接线配置为 GPIO12 TX、GPIO13 RX，三次独立按键验证、
超时退出和每键 NVS 保存。原始波形最多512个脉宽，未学齐/未显式启用时不发射。
普通 SDK 日志关闭以免混入 USB JSON，保留 USB panic 诊断。HA 的“硬件控制 → 窗帘”
页面提供三键学习、固定码启用开关和升降停；此处不包含电机位置反馈。
