# 华为云 IoT 远程控灯系统

<p align="center">
  <img src="docs/images/banner.png" alt="华为云 IoT 远程控灯系统项目封面" width="100%" />
</p>

<p align="center">
  <img alt="Java 11" src="https://img.shields.io/badge/Java-11-orange?style=flat-square" />
  <img alt="Android API 24-37" src="https://img.shields.io/badge/Android-API%2024--37-3DDC84?style=flat-square" />
  <img alt="OpenHarmony Hi3861" src="https://img.shields.io/badge/OpenHarmony-Hi3861-0A59F7?style=flat-square" />
  <img alt="Huawei Cloud IoTDA" src="https://img.shields.io/badge/Huawei%20Cloud-IoTDA-C7000A?style=flat-square" />
  <img alt="MQTT 3.1.1" src="https://img.shields.io/badge/MQTT-3.1.1-660066?style=flat-square" />
  <img alt="MIT License" src="https://img.shields.io/badge/License-MIT-green?style=flat-square" />
  <a href="https://github.com/wangtingye4-cell/huawei-cloud-smart-light/actions/workflows/android-ci.yml"><img alt="Android CI" src="https://github.com/wangtingye4-cell/huawei-cloud-smart-light/actions/workflows/android-ci.yml/badge.svg?branch=main" /></a>
</p>

> Android App × 华为云 IoTDA × OpenHarmony Hi3861  
> 把“手机指令 → 云端路由 → 开发板执行”整理成了一个可读、可构建、可复现的工程仓库。

这是一个从课程项目整理而来的端云协同控灯项目：手机端通过华为云 IoTDA 下发命令，Hi3861 开发板通过 MQTT 接收并执行开关、RGB 调色、光敏自动模式和软件倒计时。仓库保留了最终控制链路，补齐了依赖与构建说明，并把原先直接写在源码里的云端凭据、Wi-Fi 密码移出了版本管理。

## 项目一览

| 层次 | 技术 | 主要实现 |
| --- | --- | --- |
| Android 客户端 | Java 11、Material 3、华为云 Java SDK 3.1.9 | 四类命令封装、RGB 滑条、模式切换、定时输入校验、后台线程下发 |
| 云端 | 华为云 IoTDA | 设备接入与身份鉴权、`CreateCommand` 命令 API、MQTT 消息路由 |
| 设备固件 | C、OpenHarmony / LiteOS-M、lwIP | 自建 MQTT 3.1.1 最小客户端、命令响应、三路 PWM、ADC、软件倒计时 |
| 工程化 | Gradle、Git、JUnit、Markdown 文档 | 配置外置、依赖补齐、4 个单元测试、协议 / 架构 / 部署 / 验证文档 |

## 界面预览

<p align="center">
  <img src="docs/images/app-home.png" alt="Android App 实际运行截图" width="340" />
</p>

<p align="center"><sub>Android 模拟器中的实际截图；未连接真实云设备，界面启动后默认手动模式、定时 5 秒。</sub></p>

| 控制能力 | 云端命令 | 效果 |
| --- | --- | --- |
| 手动开关 | `ON_OFF` | 通过 `value=ON/OFF` 开关灯，并切回手动模式 |
| RGB 调色 | `SET_COLOR` | 三路 1–99 占空比控制红 / 绿 / 蓝 PWM |
| 光敏自动 | `SET_MODE` | `AUTO` 下按 ADC 阈值自动开关，`MANUAL` 回到手动 |
| 定时控制 | `SET_TIMER` | 倒计时结束后执行开灯或关灯，并退出自动模式 |

## 系统架构

![系统架构图](docs/images/architecture.png)

一次“手机开灯”的路径：

1. 用户点击 App 按钮，`CloudController` 在后台线程中调用华为云 Java SDK 的 `CreateCommand`。
2. IoTDA 把命令下发到设备订阅的 `$oc/devices/{device_id}/sys/commands/#`。
3. `ParseCommand` 更新状态，`UpdateLightHardware` 刷新三路 PWM；自动模式和倒计时由主循环继续处理。
4. 固件向 `.../sys/commands/response/request_id={request_id}` 发布 `{"result_code":0}`，完成命令响应。

> App 中的“指令已发送”只代表云端 API 接受了请求，不代表设备已经执行；当前版本没有把设备执行结果回传到界面。

## 工程亮点

- **设备端手写 MQTT 3.1.1 最小子集**：在 lwIP socket 上拼装 CONNECT、SUBSCRIBE、PUBACK、PUBLISH、PINGREQ，完成设备认证、命令订阅、请求 ID 响应和断线重连，而不是只调用一个封装好的 MQTT 库。
- **处理了云端命令的“响应”闭环**：从下发主题里取出 `request_id`，按 IoTDA 约定发布处理结果，避免设备已经执行但平台仍认为命令超时。
- **PWM / ADC 逻辑统一收口**：RGB 值限制在 1–99，调色前先停止三路 PWM 再按新占空比启动；自动模式使用 800 / 1200 两个阈值形成回差，减少阈值附近来回切换。
- **把课程代码整理成可交付工程**：华为云 AK/SK、项目 ID、设备 ID、MQTT 密码和 Wi-Fi 配置全部移出跟踪文件，改用 `local.properties` 与配置模板；补入 `wifi_connector` 依赖、单元测试、架构 / 协议 / 部署文档和验证记录。
- **如实记录验证边界**：Android 端有构建、单测和模拟器运行证据；固件和真实云端联调没有在本机复测，文档中明确标出，避免把课程原型说成生产系统。

## 快速开始

### 1. 准备云端资源

在华为云 IoTDA 创建 MQTT + JSON 产品，定义服务 `environment`，添加 `ON_OFF`、`SET_COLOR`、`SET_TIMER`、`SET_MODE` 四条命令，注册设备并取得 MQTT 连接参数。完整表格和步骤见 [云端与本地配置](docs/setup.md)。

### 2. 构建 Android App

```bash
cd android
cp local.properties.example local.properties
# 编辑 local.properties，填入自己的 SDK 路径和 IoTDA 配置
./gradlew testDebugUnitTest assembleDebug
```

Windows 使用 `gradlew.bat`。Debug APK 输出到 `android/app/build/outputs/apk/debug/app-debug.apk`。配置项说明见 [Android README](android/README.md)。

### 3. 配置固件

```bash
cp firmware/include/smart_light_config.example.h firmware/include/smart_light_config.h
```

填写 Wi-Fi、IoTDA 设备接入地址、MQTT 三元组，再按 [固件说明](firmware/README.md) 把 `firmware/` 放进 Hi3861 的 OpenHarmony 工程编译。**如果上层工程里仍保留 `easy_wifi/src:easy_wifi` 目标，需要移除**，因为本模块已经自带 `wifi_connector.c/h`，否则会重复定义 `ConnectToHotspot`。

## 验证与边界

| 检查项 | 当前状态 |
| --- | --- |
| Android Debug 构建 | 通过；AGP 9.5.0、Gradle 9.6.0、JDK 25，40 个任务 |
| GitHub Actions Android CI | 通过；自动执行单元测试、Debug 构建并上传 APK 产物 |
| 命令参数单元测试 | 4 / 4 通过，位于 `android/app/src/test` |
| Android 模拟器运行 | 通过；README 截图为真实模拟器画面，缺配置提示也有截图记录 |
| 固件交叉编译 / 烧录 | 未在本机验证；需要完整 Hi3861 OpenHarmony 工程和工具链 |
| 真实云端命令链路 | 整理后未重新联调；需要自己的 IoTDA 实例、设备与固件 |
| 公开预编译固件 | 不提供；镜像会嵌入 Wi-Fi 与 MQTT 凭据，不能公开分发 |

详细结果、环境与未验证项见 [验证记录](docs/verification.md)。

## 仓库结构

```text
.
├── android/                      # Android Studio 工程（Java + Gradle Wrapper）
│   ├── app/src/main/java/...     # MainActivity、CloudController
│   ├── app/src/test/...          # 4 个命令参数单元测试
│   └── local.properties.example  # 本地云端配置模板
├── firmware/                     # Hi3861 应用侧源码
│   ├── BUILD.gn
│   ├── include/                  # 配置模板（真实配置被忽略）
│   └── src/
│       ├── smart_light_entry.c   # MQTT + PWM + ADC + 定时主逻辑
│       └── wifi_connector.c/.h   # 课程 easy_wifi 的 Wi-Fi 连接辅助
├── docs/                         # 架构、协议、配置、简历讲解与验证记录
├── NOTICE                        # 第三方示例代码来源说明
├── LICENSE
└── README.md
```

## 文档导航

- [架构与流程](docs/architecture.md)：模块划分、主循环、设计取舍
- [设备侧协议](docs/device-protocol.md)：主题、四条命令、响应格式和参数约束
- [云端与本地配置](docs/setup.md)：从 IoTDA 到 Android / 固件的完整配置步骤
- [简历与面试使用说明](docs/resume-notes.md)：简历条目、30 秒 / 2 分钟讲法、常见追问和不能夸大的边界
- [原文件取舍清单](docs/source-inventory.md)：哪些课程文件进入仓库、哪些没有进入、为什么
- [验证记录](docs/verification.md)：构建、测试、截图和未验证项

## 说明

本项目起点是课程作业，当前仓库是面向作品集展示和复现的整理版。功能、代码来源和验证边界都尽量写清楚；准备投简历或面试时，请按自己的真实分工讲解，具体建议见 [简历与面试使用说明](docs/resume-notes.md)。

## 许可证

本项目采用 [MIT 许可证](LICENSE)。`firmware/src/wifi_connector.c/.h` 来自课程提供的 OpenHarmony `easy_wifi` 示例，原始工程声明为 Apache License 2.0，来源与名称变更见 [NOTICE](NOTICE)。
