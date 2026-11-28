# 小李语音终端

ESP32 运行小智固件，负责配网、本地唤醒、录音、播放、显示和板载外设。语音对话需要 [小李 Go 服务端](https://github.com/mnhkahn/xiaoli/blob/de083dccbdd43ea94f62344495ee52fc51e2f38f/server/README.md)，由服务端完成 ASR、LLM 和 TTS。Toolbox 用子模块固定了这两部分的源码版本。

## 接入服务端

```text
ESP32 ── HTTPS /xiaozhi/ota/ ──→ 小李服务端
      ←── WebSocket 地址、token 和协议版本
ESP32 ←────── WebSocket ──────→ 小李服务端 → ASR / LLM / TTS
      Opus 音频和 JSON 控制消息
```

1. **准备服务端。** 两套固件默认的 OTA 地址是 `https://xiaoli-server.fly.dev/xiaozhi/ota/`，设备需由该服务的管理员授权。自建时从子模块的仓库根目录按服务端 README 部署，配置模型及 ASR/TTS provider 的密钥，启用 `XIAOLI_DIRECT_DEVICE_SERVER=true`。
2. **填对两端地址。** 服务端的 `PUBLIC_BASE_URL` 填板子能访问的服务根地址，例如 `https://xiaoli.example.com`。板子的 `CONFIG_OTA_URL` 用同一地址加 `/xiaozhi/ota/`。服务端返回的 WebSocket 地址会带上 `/xiaozhi/v1/`，固件使用返回的地址连接。已有构建用下节的 `menuconfig` 修改 `Xiaozhi Assistant → Default OTA URL`。
3. **授权设备并配网。** 将板子自身的 Wi-Fi MAC 加入服务端的 `ALLOWED_DEVICE_IDS`；这是固件请求里的 `Device-Id`。启用服务端认证并配置 `SERVER_AUTH_KEY`，由 OTA 接口向授权设备下发 WebSocket 凭据。首次启动按屏幕提示连板子的配网热点，打开 `http://192.168.4.1` 选择 2.4 GHz Wi-Fi；Trae C3 长按右侧最下键可重新进入配网。
4. **逐段验证。** 先访问服务端的 `/health`，从板子串口日志确认它能拿到 OTA 配置。WebSocket 在需要音频通道时才连接，唤醒或用对话键开始一轮，确认串口连接成功并听到语音回复。OTA 返回 403 时检查设备白名单；拿到配置却连不上时检查 WebSocket 地址、代理的 Upgrade 转发和设备认证。

### 局域网联调

在与板子互通的可信网络运行本地测试服务。固件开机会向 UDP 8989 广播发现，发现成功后优先使用本地 OTA 地址；发现超时或本地请求失败再尝试正常 OTA。

从 `firmware/xiaozhi/xiaoli` 目录执行，先把三个变量改为实际值。

```sh
release_tag=vX.Y.Z                 # 已发布的 cyeam-cli 标签
lan_ip=192.168.1.10               # 测试主机的局域网 IP
device_id=aa:bb:cc:dd:ee:ff        # 板子的 Wi-Fi MAC

docker build --platform linux/amd64 -f server/Dockerfile \
  --build-arg CYEAM_VERSION="$release_tag" -t xiaoli-server:hwtest .
docker run -d --rm --name xiaoli-hwtest -p 8080:8080 \
  -e "PUBLIC_BASE_URL=http://$lan_ip:8080" \
  -e XIAOLI_DIRECT_DEVICE_SERVER=true \
  -e "ALLOWED_DEVICE_IDS=$device_id" \
  -e ENABLE_SERVER_AUTH=true \
  -e "SERVER_AUTH_KEY=$(openssl rand -hex 32)" \
  xiaoli-server:hwtest
curl --fail "http://$lan_ip:8080/health"
python3 server/tools/xiaoli_hwtest.py serve --no-docker --host "$lan_ip"
```

固定版本的 Go 容器监听 8080，发现脚本在这里仅负责回应 UDP。启动后重启板子，从串口核对发现到的地址和发起对话时的 WebSocket 连接。完整语音对话还需要服务端的 ASR、LLM 和 TTS 配置。结束后用 Ctrl-C 停止发现脚本，再运行 `docker stop xiaoli-hwtest`。 [发现工具源码](https://github.com/mnhkahn/xiaoli/blob/de083dccbdd43ea94f62344495ee52fc51e2f38f/server/tools/xiaoli_hwtest.py)

## 电路图

![Trae C3 板级电路图，标出 ES8311、ST7789 和 ADC 按键](diagrams/trae-c3-schematic.svg)

Trae C3 的 ES8311、ST7789 和右侧按键已经布在成品板上。图中三个软件按键共用 GPIO0 ADC，0、1、2 是按键索引。电源键走板上硬件电路。 [Trae C3 板卡配置与核对记录](https://github.com/mnhkahn/xiaoli/tree/de083dccbdd43ea94f62344495ee52fc51e2f38f/xiaozhi-esp32/main/boards/xiaoli-trae-c3)

![S3-CAM 板级电路图，标出显示屏、麦克风和扬声器](diagrams/s3-cam-schematic.svg)

S3 的摄像头走板载 FPC，另见 [OV2640 电路图](../arduino/xiaoli_camera_webserver/diagrams/ov2640-schematic.svg)。外接 MAX98357A 的供电、共地及喇叭端子见 [功放电路图](../arduino/xiaoli_i2s_speaker_test/diagrams/max98357a-schematic.svg)。

## 构建与烧录

从本仓库根目录执行，先加载 ESP-IDF 5.5.x 的 `export.sh`。

```sh
git submodule update --init firmware/xiaozhi/xiaoli
python firmware/xiaozhi/build.py c3
python firmware/xiaozhi/build.py s3 --s3-assets \
  ../xiaoli/xiaozhi-esp32/main/boards/bread-compact-wifi-s3cam/assets.bin
```

S3 首次构建需要原项目本地的基础资源包，包含唤醒模型和资源索引。脚本把文件复制到子模块中 Git 忽略的位置，后续构建可省略 `--s3-assets`。使用自己的服务地址时运行 `python firmware/xiaozhi/build.py c3 menuconfig`，改地址并保存，再构建所选板型。S3 使用同一条命令的 `s3` profile。

镜像和 `flasher_args.json` 位于子模块的 `xiaozhi-esp32/build/c3/` 或 `xiaozhi-esp32/build/s3/`。在激活的 ESP-IDF 环境用 `python firmware/xiaozhi/xiaoli/scripts/flash_firmware.py --profile c3 --port <串口> --dry-run` 校验目标；移除 `--dry-run` 后，原项目脚本会确认、备份板子再烧录。 [完整烧录和回滚指南](https://github.com/mnhkahn/xiaoli/blob/de083dccbdd43ea94f62344495ee52fc51e2f38f/docs/flash-guide.md)
