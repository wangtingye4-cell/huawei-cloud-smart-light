# 华为云 IoT 远程控灯系统

Android App + 华为云 IoTDA + OpenHarmony Hi3861 的端云协同控灯项目。手机端通过华为云 IoTDA 下发命令，Hi3861 开发板通过 MQTT 接收并执行开关、RGB 调色、光敏自动模式和软件倒计时。

这个仓库由课程作业源码整理而来，保留了实际跑通的“App → 云 → 设备”控制链路，去掉了未接入最终固件的实验文件和课程模板，并把原先直接硬编码的凭据全部移出了源码。

<img src="docs/images/app-home.png" alt="Android App 界面截图" width="360" />

> 上图是整理后的 App 在本机 Android 模拟器中的实际截图，没有连接真实云设备。界面启动后处于手动模式，定时默认值为 5 秒。

## 功能

- **手动开关灯**：App 下发 `ON_OFF`，开发板切换 LED 总开关。
- **RGB 调色**：三路 SeekBar 分别调节 R/G/B，取值 1–99，对应三路 PWM 占空比。
- **自动模式**：App 切换 `AUTO` / `MANUAL`；`AUTO` 下开发板读取光敏传感器 ADC，按阈值自动开灯或关灯。
- **定时控制**：设置秒数和目标动作，倒计时结束后开灯或关灯。
- **命令响应**：固件处理命令后向 IoTDA 返回 `{"result_code":0}`，避免云端判定命令超时。
- **配置外置**：云端 AK/SK、设备 ID、MQTT 密码、Wi-Fi 密码均不进入 Git，改用本地模板配置。

## 系统架构

```mermaid
flowchart LR
    A["Android App<br/>Java + IoTDA SDK"] -->|"HTTPS / CreateCommand"| B["华为云 IoTDA"]
    B -->|"MQTT 1883<br/>sys/commands/#"| C["Hi3861 固件<br/>LiteOS-M"]
    C -->|"PWM GPIO10/11/12"| D["RGB LED"]
    E["光敏传感器<br/>ADC 通道 4"] --> C
    C -->|"sys/commands/response"| B
```

一次控制指令的路径：

1. 用户在 App 点击按钮，`CloudController` 在后台线程调用华为云 Java SDK 的 `CreateCommand`。
2. IoTDA 向设备下发命令，固件从 `$oc/devices/{device_id}/sys/commands/#` 收到消息。
3. `ParseCommand` 更新本地状态，`UpdateLightHardware` 统一刷新 PWM；自动模式和倒计时在主循环中执行。
4. 固件把处理结果发布到 `$oc/devices/{device_id}/sys/commands/response/request_id={request_id}`。

> App 的“指令已发送”只代表云端 API 接受了请求，不代表团端已经执行。当前版本没有把设备执行结果回传到界面。

## 仓库结构

```text
.
├── android/                     # Android Studio 工程（Java）
│   ├── app/src/main/java/...    # MainActivity、CloudController
│   ├── app/src/test/...         # 命令参数单元测试
│   ├── local.properties.example # 本地云端配置模板
│   └── gradle/                  # Gradle Wrapper 与版本目录
├── firmware/                    # Hi3861 应用侧源码
│   ├── BUILD.gn
│   ├── include/                 # 配置模板（真实配置被忽略）
│   └── src/
│       ├── smart_light_entry.c  # MQTT + PWM + ADC + 定时逻辑
│       └── wifi_connector.c/.h  # 课程 easy_wifi 的 Wi-Fi 连接辅助
├── docs/
│   ├── architecture.md          # 模块划分与关键流程
│   ├── device-protocol.md       # 云端命令与主题约定
│   ├── setup.md                 # 云端资源和本地环境配置
│   ├── resume-notes.md          # 简历表述与面试讲述要点
│   ├── source-inventory.md      # 原文件取舍清单
│   └── verification.md          # 构建、测试与未验证边界
└── README.md
```

## 快速开始

### 1. 准备云端资源

在华为云 IoTDA 创建一个设备接入实例，产品使用 MQTT、JSON，定义一个服务 `environment`，并添加四条命令：

| 命令 | 参数 | 固件行为 |
| --- | --- | --- |
| `ON_OFF` | `value`: `ON` / `OFF` | 开灯 / 关灯，并切回手动模式 |
| `SET_COLOR` | `r`、`g`、`b`: 1–99 | 更新颜色并开灯 |
| `SET_TIMER` | `time`: 秒；`action`: `ON` / `OFF` | 倒计时结束后执行动作 |
| `SET_MODE` | `mode`: `AUTO` / `MANUAL` | 切换光敏自动 / 手动模式 |

注册设备后，记录设备 ID，并按控制台或官方文档生成 MQTT 的 clientId、username、password。详细步骤见 [云端与本地配置](docs/setup.md)。

### 2. 配置并构建 Android App

```bash
cd android
cp local.properties.example local.properties
```

编辑 `local.properties`，填入：

```properties
HUAWEI_IOTDA_ENDPOINT=https://<你的实例>.st1.iotda-app.cn-north-4.myhuaweicloud.com
HUAWEI_IOTDA_PROJECT_ID=<项目 ID>
HUAWEI_IOTDA_REGION=cn-north-4
HUAWEI_IOTDA_DEVICE_ID=<设备 ID>
HUAWEI_IOTDA_AK=<IAM 用户 AK>
HUAWEI_IOTDA_SK=<IAM 用户 SK>
```

如果使用 Android Studio，直接打开 `android/` 目录；命令行构建：

```bash
cd android
./gradlew testDebugUnitTest assembleDebug
```

Windows 使用 `gradlew.bat`。Debug APK 输出到 `android/app/build/outputs/apk/debug/app-debug.apk`。

### 3. 配置并烧录固件

```bash
cp firmware/include/smart_light_config.example.h firmware/include/smart_light_config.h
```

填写 Wi-Fi、IoTDA 设备接入地址和 MQTT 连接参数，再把 `firmware/` 作为模块放进 Hi3861 的 OpenHarmony 工程中编译。具体入口、引脚和已知限制见 [固件说明](firmware/README.md)。

## 技术要点

- **Android 侧**：Java、Material 3、三路 SeekBar、Switch、后台命令线程、回调式 UI 提示；通过 `BuildConfig` 注入本地配置；华为云 Java SDK 3.1.9 负责 AK/SK 签名和 IoTDA 调用。
- **设备侧**：在裸 socket 上按 MQTT 3.1.1 手工拼装 CONNECT、SUBSCRIBE、PUBACK、PUBLISH、PINGREQ；单线程主循环统一处理收包、PWM 刷新、ADC 采样和定时；断线后延时重连。
- **硬件控制**：GPIO10/11/12 分别输出红/绿/蓝 PWM，频率 4000 Hz；占空比限制在 1–99，避免 0% / 100% 时部分驱动无法重新启动。
- **工程整理**：将原先直接写在 Java 和 C 文件里的 AK/SK、设备密码、Wi-Fi 密码移出源码；补充 `.gitignore`、配置模板、单元测试和协议文档，并保留原课程文件供核对。

## 验证情况

整理后的仓库已完成 Android Debug 构建、单元测试和模拟器界面冒烟测试；固件没有在本机交叉编译或重新烧录，完整端到端链路需要在配置自己的云端资源后复测。具体命令、结果和未验证项见 [验证记录](docs/verification.md)。

原课程版本使用过的云端与 Wi-Fi 凭据已从仓库移除。由于它们曾以明文保存在本地源码中，建议到华为云 IAM、IoTDA 和路由器把相关 AK/SK、设备密钥和 Wi-Fi 密码轮换一次后再用于公开演示。

## 已知限制与改进方向

- 固件暂未启用 TLS（当前用 1883），公网部署应改成 8883 + TLS。
- MQTT 收包假设一条命令能在一次 `recv` 中读完，缓存上限 512 字节；弱网环境需要补报文重组与长度校验。
- 倒计时按主循环节拍递减，精度受网络超时和调度影响；可以改为 `osTimer` 或基于系统 tick 的截止时间。
- 设备只返回命令响应，没有属性 / 遥测上报；App 无法显示真实灯态，也没有命令失败重试。
- Android 端为了课程演示直接使用 IAM AK/SK；正式产品应由自有后端调用 IoTDA，App 只持有短期令牌。

## 许可证

本项目采用 [MIT 许可证](LICENSE)。`firmware/src/wifi_connector.c/.h` 来自课程提供的 OpenHarmony `easy_wifi` 示例，原始工程声明为 Apache License 2.0，来源与名称变更见 [NOTICE](NOTICE)。

## 文档

- [架构与流程](docs/architecture.md)
- [设备侧协议](docs/device-protocol.md)
- [云端与本地配置](docs/setup.md)
- [简历表述与面试要点](docs/resume-notes.md)
- [原文件取舍清单](docs/source-inventory.md)
- [验证记录](docs/verification.md)
