# 小李语音终端

`xiaoli` Git 子模块固定了小李使用的小智源码、C3/S3 板卡配置、分区表和表情资源。语音后端和本地硬件诊断也可从该版本查阅。项目内的 OTA 配置沿用原来的小李服务地址。

从本仓库根目录执行，先加载 ESP-IDF 5.5.x 的 `export.sh`。

```sh
git submodule update --init firmware/xiaozhi/xiaoli
python firmware/xiaozhi/build.py c3
python firmware/xiaozhi/build.py s3 --s3-assets \
  ../xiaoli/xiaozhi-esp32/main/boards/bread-compact-wifi-s3cam/assets.bin
```

S3 构建另外需要原项目本地的基础资源包，其中包含唤醒模型和资源索引。首次构建用 `--s3-assets` 指定文件，脚本将它复制到子模块中 Git 忽略的位置，后续构建可省略该参数。

每个板型有自己的 `sdkconfig` 和输出目录，镜像和 `flasher_args.json` 位于 `xiaoli/xiaozhi-esp32/build/c3/` 或 `xiaoli/xiaozhi-esp32/build/s3/`，相对于本目录。设备备份和烧录使用小李原项目的流程。 [烧录指南](https://github.com/mnhkahn/xiaoli/blob/de083dccbdd43ea94f62344495ee52fc51e2f38f/docs/flash-guide.md) · [本地硬件诊断](https://github.com/mnhkahn/xiaoli/blob/de083dccbdd43ea94f62344495ee52fc51e2f38f/docs/xiaoli-local-hwtest.md)
