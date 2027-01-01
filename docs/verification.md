# 验证记录

- 日期：2027-01-01（本机时间，UTC+8）
- 系统：Windows
- Android：Android Gradle Plugin 9.5.0，Gradle 9.6.0，JDK 25.0.4（Android Studio 自带 JBR），compileSdk 37，minSdk 24
- 模拟器：Android Studio AVD `Medium_Phone_API_37.0`（1080 × 2400，无窗口模式）

## 已执行的验证

### 1. Android 单元测试与 Debug 构建

在 `android/` 下执行，使用本机 SDK，`local.properties` 中只填写了 `sdk.dir`，没有填写任何云端凭据：

```powershell
.\gradlew.bat testDebugUnitTest assembleDebug --no-daemon --stacktrace
```

结果：

```text
BUILD SUCCESSFUL in 55s
40 actionable tasks: 40 executed
```

- JUnit 测试：`CloudControllerTest`，4 个测试，0 失败、0 错误、0 跳过；覆盖开关、RGB、模式、定时四类命令的参数构造。
- Debug APK：`app/build/outputs/apk/debug/app-debug.apk`，10,612,397 字节。
- 生成的 `BuildConfig` 中 `IOTDA_ENDPOINT`、`IOTDA_PROJECT_ID`、`IOTDA_REGION`、`IOTDA_DEVICE_ID`、`IOTDA_AK`、`IOTDA_SK` 均为空字符串（通过 `javap -constants` 检查）。

### 2. 模拟器安装与启动

```powershell
adb install -r app/build/outputs/apk/debug/app-debug.apk
adb shell am start -W -n com.example.smartlight/.MainActivity
```

结果：

- 安装成功（`Performing Streamed Install` / `Success`）；
- Activity 冷启动成功，`TotalTime: 3291` ms；
- `dumpsys activity activities` 显示 `topResumedActivity=com.example.smartlight/.MainActivity`；
- 启动和操作后 logcat 未出现 `FATAL EXCEPTION`。

界面截图（模拟器，未连接真实设备）：

![Android App 界面](images/app-home.png)

### 3. 未配置云端时的错误路径

在没有填写云端凭据的 APK 中点击“手动开灯”，命令线程在发请求前被配置检查拦截，界面显示：

```text
失败: 缺少云端配置 IOTDA_ENDPOINT，请检查 local.properties
```

Toast 很快消失，自动化的 UI 层级 dump 没有抓到，但屏幕截图记录了提示，且进程没有崩溃：

![缺少云端配置时的提示](images/config-error.png)

这说明“空配置也能构建”“缺配置时给出可读错误而不是崩溃”两个目标都已验证。真实云端命令链路仍未验证，见下文。

### 4. 旧凭据清理检查

从原始 `CloudController.java` 和 `demo_entry.c` 中提取 9 个敏感字段（AK、SK、项目 ID、设备 ID、Wi-Fi 名称/密码、MQTT 用户名、MQTT 密码、设备接入域名），在整理后的 42 个文本/源码文件中逐个搜索：

```text
RESULT: PASS (no original secret value found)
```

同时对 Debug APK 做了原始密钥的字节搜索，未发现这些长密钥值；非空字段的最终保证仍以“BuildConfig 全为空字符串”的检查为准（APK 内的字符串可能被压缩，单纯字节搜索不是密码学保证）。

### 5. 后续复核与依赖补齐

- 2027-01-01 再次用仓库的全新克隆做 Android 验证：只补了本机 `local.properties` 的 SDK 路径，`testDebugUnitTest` 与 `assembleDebug` 仍成功（44 秒，40 个任务，4 个测试全部通过），确认安卓源码没有依赖未提交文件。
- 复核发现最终固件入口调用了 `ConnectToHotspot`，原仓库只引用了工程外的 `easy_wifi`。现已在 `firmware/src/` 补入 `wifi_connector.c/.h`，并在 `firmware/BUILD.gn` 中直接编译；内容与最终课程归档中的版本一致，来源见 `NOTICE`。
- 课程归档 `app.zip` 中有一份 2026-11-09 编译的 `OHOS_Image.bin`，包含最终的四类命令；但它嵌入旧 Wi-Fi、设备 ID 和 MQTT 密码，因此没有纳入仓库。该镜像不是当前仓库重新编译的产物。

### 6. GitHub Actions Android CI

`.github/workflows/android-ci.yml` 会在 `android/` 或工作流文件变化时运行：

- 运行器：`ubuntu-latest`
- 环境：Temurin JDK 25，使用运行器自带 sdkmanager 安装 `platforms;android-37.0` 和 `build-tools;36.0.0`
- 步骤：`testDebugUnitTest`、`assembleDebug`，并发上传 `app-debug.apk` 作为 Actions artifact
- 结果：workflow run `53113140107` 成功（[查看运行](https://github.com/wangtingye4-cell/huawei-cloud-smart-light/actions/runs/53113140107)）
- 说明：CI 只覆盖 Android 端，不覆盖固件交叉编译、烧录和真实云端联调

第一次运行失败的原因是 `android-actions/setup-android@v3` 试图安装已经下线的 `tools` 包；改用运行器自带的 `sdkmanager` 后通过。该记录只说明 CI 环境搭建经验，不代表固件链路已经验证。

## 尚未验证的内容

- **固件编译**：本机没有完整的 OpenHarmony Hi3861 源码树、交叉工具链和 `hb` 构建环境，`firmware/BUILD.gn` 没有经过实际编译。补入 `wifi_connector.c/.h` 后仍需在真实的 Hi3861 构建环境中验证是否存在重复符号或其他配置问题。
- **固件烧录与硬件行为**：没有连接 Hi3861 开发板、RGB LED、光敏传感器，因此 PWM 调光、ADC 阈值、倒计时和断线重连都未在整理后的版本上复测。
- **真实云端命令链路**：没有使用真实华为云 IoTDA 实例、AK/SK 和设备三元组，App 的 `CreateCommand` 请求、设备在线状态、命令响应均未在本机验证。
- **TLS、弱网和长报文**：当前代码本身未实现，因此未测试。

## 复现方法

1. 在 `android/local.properties` 填入自己的 SDK 路径和云端配置；
2. 执行上面的 Gradle 命令；
3. 启动任意 API 24+ 模拟器或真机，安装 APK 并打开应用；
4. 若要验证完整链路，需要同时在 IoTDA 创建 `environment` 服务与四条命令、注册设备并烧录配置好的固件。

验证记录中的截图是整理后 APK 的真实运行画面，不是设计稿。README 和架构文档中的 `banner.png`、`architecture.png` 是为展示和说明制作的示意图，不属于运行验证证据；真正用于验证的是 `app-home.png` 和 `config-error.png`。
