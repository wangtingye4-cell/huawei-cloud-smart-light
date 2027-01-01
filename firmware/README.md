# Hi3861 固件

固件运行在润和 Hi3861（OpenHarmony / LiteOS-M）开发板上，负责：

- 连接 Wi-Fi 与华为云 IoTDA 的设备 MQTT 接入地址；
- 订阅 `$oc/devices/{device_id}/sys/commands/#`；
- 解析 `ON_OFF`、`SET_COLOR`、`SET_MODE`、`SET_TIMER` 四类命令；
- 通过三路 PWM 控制 RGB LED，通过 ADC 读取光敏传感器，并执行软件倒计时；
- 向 `.../sys/commands/response/request_id=...` 返回 `{"result_code":0}`。

## 硬件与引脚

| 功能 | 引脚 / 通道 | 说明 |
| --- | --- | --- |
| 红灯 | GPIO10，PWM1 | `IoTPwmStart(..., 4000)` |
| 绿灯 | GPIO11，PWM2 | 同上 |
| 蓝灯 | GPIO12，PWM3 | 同上 |
| 光敏传感器 | ADC 通道 4 | `AUTO` 模式下按阈值 800 / 1200 切换灯状态 |

RGB 三路占空比限制在 1–99，避免部分 PWM 驱动在 0% 或 100% 时出现无法重新启动的问题。具体以手中开发板的原理图为准。

## 配置

1. 在 `include/` 下复制模板：

   ```bash
   cp firmware/include/smart_light_config.example.h firmware/include/smart_light_config.h
   ```

   这一步在仓库根目录执行；进入 `firmware/` 后则相应缩短路径。

2. 填写 `smart_light_config.h`：
   - `SMART_LIGHT_WIFI_SSID` / `SMART_LIGHT_WIFI_PSK`：开发板要连接的 2.4 GHz Wi-Fi；
   - `SMART_LIGHT_MQTT_HOST`、`SMART_LIGHT_MQTT_PORT`：IoTDA 设备接入地址与端口；
   - `SMART_LIGHT_MQTT_CLIENT_ID`、`SMART_LIGHT_MQTT_USERNAME`、`SMART_LIGHT_MQTT_PASSWORD`：控制台为设备生成的 MQTT 三元组。

   `smart_light_config.h` 已写入 `.gitignore`。不要把它、真实密码或 `device_secret` 提交到仓库。

> 仓库不提供预编译 `OHOS_Image.bin`。当前固件在编译期把 Wi-Fi 与 MQTT 凭据写入镜像，公开二进制会同时泄露这些配置；请按本节填入自己的参数后重新编译。

## 接入 OpenHarmony 工程

当前目录只包含应用侧源码，不是完整的 OpenHarmony 源码树。将它放入你使用的 Hi3861 工程：

```text
applications/sample/wifi-iot/app/
└── smart_light/
    ├── BUILD.gn
    ├── include/
    └── src/
        ├── smart_light_entry.c
        ├── wifi_connector.c
        └── wifi_connector.h
```

`wifi_connector.c/h` 是最终固件调用的 Wi-Fi 连接辅助代码，已随本模块提供，不再依赖工程外的 `easy_wifi/src` 目录。其来源说明见仓库根目录的 `NOTICE`。

把模块加入上层 `applications/sample/wifi-iot/app/BUILD.gn` 的依赖中：

```gn
group("app") {
  deps = [
    # ... 原有模块
    "smart_light:smart_light",
  ]
}
```

**如果原课程的上层 `BUILD.gn` 里还保留着 `easy_wifi/src:easy_wifi`，请把它去掉**，否则会和本模块里的 `wifi_connector.c` 重复定义 `ConnectToHotspot`，链接时报错。

然后在 OpenHarmony 根目录执行课程环境常用的 `hb build -f`（或你在用的构建脚本）。不同课程镜像的构建入口可能不同，以实际环境为准。

> 本仓库是在原课程工程上整理而来。`BUILD.gn` 的模块路径和 SDK 依赖沿用原工程，没有在本机交叉编译，也没有在开发板上重新烧录验证；详见根目录 README 的“验证情况”。

## 代码入口

- `src/smart_light_entry.c`：唯一的业务入口，`SYS_RUN(mqttDemoEntry)` 创建 `mqttDemoTask`；
- `src/wifi_connector.c/.h`：课程 `easy_wifi` 示例中的 `ConnectToHotspot` 实现，负责 Wi-Fi 连接和 DHCP；
- `mqttDemoTask`：Wi-Fi 连接、TCP 建连、MQTT CONNECT / SUBSCRIBE、收包、PING、重连；
- `ParseCommand`：从命令 JSON 中提取字段；
- `UpdateLightHardware`：统一更新三路 PWM。

## 已知限制

- MQTT 报文在单个 512 字节缓冲区中解析，默认一条命令能在一次 `recv` 中读完；弱网下的 TCP 拆分、粘包和大于 512 字节的报文没有做完整缓冲。
- TLS 未启用，使用 1883 端口；公网部署应改为 8883 + TLS。
- 定时器按主循环节拍递减，精度取决于网络接收超时和调度，不是硬件定时器。
- 只上报命令响应，没有实现设备属性 / 遥测上报；App 显示“已发送”不代表已经拿到设备执行结果。
