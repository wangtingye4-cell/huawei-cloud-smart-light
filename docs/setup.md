# 云端与本地配置

本文按“先建云端模型，再配 App，最后烧固件”的顺序说明。华为云控制台字段和域名会随区域、实例版本变化，请以你账号下的实际页面为准。

## 1. 准备华为云 IoTDA

### 1.1 创建实例和产品

1. 在华为云 IoTDA 控制台创建设备接入实例（原课程项目使用 `cn-north-4` 区域，可按实际区域调整）。
2. 创建产品，协议选择 MQTT，数据格式选择 JSON。
3. 新建服务，服务 ID 填 `environment`。App 的 `CloudController.SERVICE_ID` 和固件命令解析都对应这个值。
4. 在服务下创建四条命令：

| 命令名 | 参数名 | 数据类型 | 取值 |
| --- | --- | --- | --- |
| `ON_OFF` | `value` | string / enum | `ON`、`OFF` |
| `SET_COLOR` | `r`、`g`、`b` | int | 1–99 |
| `SET_TIMER` | `time`、`action` | int、string / enum | 正数秒；`ON`、`OFF` |
| `SET_MODE` | `mode` | string / enum | `AUTO`、`MANUAL` |

参数名必须与固件和 App 一致，否则即使命令送达，设备也读不到对应字段。

### 1.2 注册设备并取得 MQTT 参数

1. 在产品下注册一个设备，记录设备 ID。
2. 在设备详情或“设备接入信息”中取得 MQTT 接入地址、clientId、username、password。
3. 如果控制台要求自行生成，按以下关系填写：

```text
clientId = {device_id}_0_0_{timestamp}
username = {device_id}
password = 使用 device_secret 与 timestamp 按华为云 MQTT 接入规则计算的 HMAC-SHA256 十六进制值
```

`timestamp` 通常形如 `yyyyMMddHH`，必须与 clientId 后缀一致。password 不是 IAM 的 SK，也不是直接填 device_secret。控制台或官方示例生成的连接参数更稳妥；如果连接返回认证失败，先在控制台重新生成 MQTT 参数，不要反复改固件协议代码。

> 原课程源码中的 clientId 带有时间戳，整理后仍通过配置项传入。时间戳过期或设备密钥变更后，需要重新生成 password 和 clientId。

### 1.3 准备 App 使用的 IAM 凭据

1. 创建 IAM 用户，只授予 IoTDA 所需权限，不要使用主账号的永久 AK/SK。
2. 为 IAM 用户创建访问密钥（AK/SK），记录项目 ID、区域和 IoTDA 应用接入地址。
3. App 使用的 endpoint 形如：

```text
https://{instance-id}.st1.iotda-app.cn-north-4.myhuaweicloud.com
```

设备 MQTT 的地址则形如：

```text
{instance-id}.st1.iotda-device.cn-north-4.myhuaweicloud.com
```

两者用途不同，不要混填。

## 2. 配置 Android App

从模板创建本地配置（该文件被 `.gitignore` 忽略）：

```bash
cd android
cp local.properties.example local.properties
```

填写：

| 键 | 用途 |
| --- | --- |
| `sdk.dir` | 本机 Android SDK 路径，Android Studio 通常会自动写入 |
| `HUAWEI_IOTDA_ENDPOINT` | IoTDA 应用接入地址（App 调 API 用） |
| `HUAWEI_IOTDA_PROJECT_ID` | 华为云项目 ID |
| `HUAWEI_IOTDA_REGION` | 区域，例如 `cn-north-4` |
| `HUAWEI_IOTDA_DEVICE_ID` | 目标设备 ID |
| `HUAWEI_IOTDA_AK` | IAM 用户 AK |
| `HUAWEI_IOTDA_SK` | IAM 用户 SK |

`app/build.gradle.kts` 会优先读取 `android/local.properties`，其次读取同名环境变量，再写入 `BuildConfig`。云端值缺失时，App 不会崩溃，点击控制按钮会在界面上提示缺少对应配置。

构建：

```bash
cd android
./gradlew testDebugUnitTest assembleDebug
```

Windows：

```powershell
cd android
.\gradlew.bat testDebugUnitTest assembleDebug
```

如果提示 JDK 版本或 Android SDK 不匹配，先在 Android Studio 中打开工程并让它同步 Gradle。工程当前使用 AGP 9.5.0、Gradle 9.6.0、compileSdk 37、minSdk 24；如果本机 Android Studio 较旧，优先升级 IDE 或把版本调整为你环境支持的组合。

## 3. 配置并接入固件

1. 复制模板：

   ```bash
   cp firmware/include/smart_light_config.example.h firmware/include/smart_light_config.h
   ```

2. 填写 Wi-Fi（2.4 GHz）、MQTT 地址、端口、clientId、username、password。
3. 把 `firmware/` 作为 `smart_light` 模块加入 Hi3861 的 OpenHarmony 工程，并在上层 `BUILD.gn` 的依赖中引用。具体见 [固件 README](../firmware/README.md)。
4. 编译并烧录到开发板。
5. 在 IoTDA 控制台查看设备是否在线，并确认订阅主题为 `$oc/devices/{device_id}/sys/commands/#`。

## 4. 端到端检查

建议按以下顺序排查：

1. **设备在线**：IoTDA 控制台显示设备在线，说明 Wi-Fi、MQTT 地址和三元组基本正确。
2. **云端下发**：从控制台向 `ON_OFF` 发送 `{"value":"ON"}`，观察串口是否打印解析日志、LED 是否变化。
3. **App 下发**：保持同一设备 ID，点击 App 的“手动开灯”，确认云端命令记录和串口日志都出现。
4. **命令响应**：确认设备向 `sys/commands/response/request_id=...` 发布 `{"result_code":0}`。
5. **自动模式**：切到 `AUTO`，遮挡/照亮光敏传感器，检查阈值附近是否切换。
6. **定时**：设置 5 秒，观察实际触发时间；当前实现会略慢于设定值，属于已知限制。

## 5. 安全注意事项

- 不要把 `android/local.properties`、`firmware/include/smart_light_config.h`、APK 签名文件或任何真实 AK/SK 提交到仓库。
- 截图、日志和 issue 中也要遮挡设备 ID、密钥和 Wi-Fi 名称。
- 原课程目录里曾以明文保存 AK/SK、设备接入密码和 Wi-Fi 密码；既然这些文件曾被放到本地源码中，建议在公开演示前更换 IAM AK/SK、重置设备密钥并修改 Wi-Fi 密码。
- 课程演示可以直接把 IAM 凭据写入构建配置；正式产品应把华为云调用移到自有后端，App 端只保存短期访问令牌。
