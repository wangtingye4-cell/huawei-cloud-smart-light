# 原文件取舍清单

整理时保留了原始下载目录，不做删除或覆盖：

- 固件目录 `mqtt_temp-humi_sensor_hc/`
- Android 作业目录 `zuoye/`

下面是“什么进了仓库、什么没有、为什么”的对应关系。

## 固件目录

| 原文件 | 处理 | 原因 |
| --- | --- | --- |
| `demo_entry.c` | 重命名为 `firmware/src/smart_light_entry.c`，凭据改为配置宏 | 唯一包含最终控灯逻辑的入口：MQTT 自建连、四类命令、PWM、光敏 ADC、定时、命令响应 |
| `BUILD.gn` | 重写为 `firmware/BUILD.gn` | 原文件同时列了 `demo_entry.c` 和 `mqtt_task.c`；现在只编译实际入口，并加入 `include` 目录 |
| `mqtt_task.c`、`mqtt_task.h` | 未纳入 | 旧版 MQTT 适配层，最终入口没有调用；与最终入口使用不同的固定密码集合。原文件仍留在原目录，便于对照 |
| `mqtt_ohos.c`、`mqtt_ohos.h` | 未纳入 | `.c` 只有说明性注释，没有可用实现，属于未完成实验 |
| `aht20.c`、`aht20.h` | 未纳入 | AHT20 温湿度驱动，最终入口没有引用，也没有遥测上报逻辑 |
| `temp-humi_sensor.c`、`temp-humi_sensor.h` | 未纳入 | 温湿度传感器的初始化/读取封装，未接入最终控灯入口 |
| 课程归档 `app/easy_wifi/src/wifi_connector.c`、`.h` | 纳入 `firmware/src/` | 最终入口调用了 `ConnectToHotspot`，但原先只保留了对工程外 `easy_wifi` 的头文件引用。整理后补入这两个依赖，并采用内容相同的最新课程版本（11 月 23 日快照中的 `wifi_connecter.*`，仅按当前包含名改回 `wifi_connector.*`） |

如果把温湿度也作为项目功能，需要补充 I2C/传感器初始化、读取、MQTT 属性或消息上报、App 展示，并重新验证；当前仓库不把它写成已实现功能。

## Android 工程

| 原路径 | 处理 | 说明 |
| --- | --- | --- |
| `app/src/main/java/.../MainActivity.java` | 改包名后纳入 `android/` | 保留界面逻辑，修正定时输入校验和 Toast 文案 |
| `app/src/main/java/.../CloudController.java` | 改包名后纳入 `android/` | 保留 SDK 调用与四类命令，移除硬编码 AK/SK、设备 ID、项目 ID、区域、endpoint |
| `app/src/main/res/**` | 纳入 `android/` | 保留布局、图标、主题；应用名和主题名改为 SmartLight |
| `app/src/main/AndroidManifest.xml` | 纳入 `android/` | 只更新主题名，保留网络权限和启动 Activity |
| `app/build.gradle.kts`、根构建文件、`gradle/**`、`gradlew*` | 纳入 `android/` | 保留 Android Studio 工程结构与 Gradle Wrapper；加入本地配置注入和 `BuildConfig` |
| `app/src/test/**`、`app/src/androidTest/**` | 原占位测试未纳入 | 原测试只是 `2 + 2 == 4` 和包名检查；替换为真正的命令参数单元测试，删除无实际断言的设备测试 |
| `app/src/main/keepRules/rules.keep` | 纳入 | 保留 R8 规则文件 |
| `local.properties` | 未纳入，提供 `local.properties.example` | 包含本机 SDK 路径；整理版用它承载不应提交的云端配置 |
| `.gradle/`、`.idea/`、`build/`、`app/build/` | 未纳入 | Gradle、IDE 和构建缓存 |
| `app.zip` | 未纳入 | 查看内容后确认是课程示例源码包（easy_wifi、demolink、iothardware、samgr 等示例），不是本项目的 Android 工程备份 |
| 旧 `app-debug.apk` | 未纳入 | 构建产物，且旧包内包含硬编码凭据；应从源代码重新构建 |

## 整理时做的代码改动

- Android 包名从 `com.example.zuoye` 改为 `com.example.smartlight`，根工程名和主题名同步修改。
- `CloudController` 改为从 `BuildConfig` 读取云端配置，缺少配置时返回明确错误。
- 定时秒数增加整数解析、范围和空值校验。
- 成功提示改为“指令已发送”，区分“云端受理”和“设备执行成功”。
- 新增 `CloudControllerTest`，覆盖四类命令的参数构造。
- 固件只保留最终入口，并入 `stdint.h`、配置模板头文件和环境宏；补入 `wifi_connector.c/.h`，构建时不再依赖工程外的 `easy_wifi` 目录（若上层仍列出旧 `easy_wifi` 目标，需要移除，避免重复符号）。
- 补充 `.gitignore`，覆盖本地配置、构建产物、签名文件和 IDE 文件。

## 没有改变的事实

- 固件仍然使用 1883 端口的明文 MQTT，没有改成 TLS。
- 固件仍然使用单次 `recv` 的 512 字节缓冲。
- 固件没有上报遥测数据，也没有把 AHT20 接入主流程。
- Android 端的云端调用方式仍是直接使用 IAM AK/SK 的课程演示方案。
