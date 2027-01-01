# 架构与流程

## 总体结构

![系统架构总览](images/architecture.png)

系统由三个职责清晰的部分组成：

| 部分 | 位置 | 职责 |
| --- | --- | --- |
| Android 客户端 | `android/app/src/main/java/com/example/smartlight` | 采集用户输入，通过 IoTDA SDK 下发命令，负责界面状态和提示 |
| 华为云 IoTDA | 云端 | 设备身份管理、命令 API、MQTT 消息路由 |
| Hi3861 固件 | `firmware/src/smart_light_entry.c` | 连网、订阅命令主题、解析命令、控制 GPIO/PWM、读取 ADC、回复响应 |

```mermaid
sequenceDiagram
    participant U as 用户
    participant A as Android App
    participant C as 华为云 IoTDA
    participant F as Hi3861 固件
    participant L as RGB LED / 光敏

    U->>A: 点击开灯 / 调色 / 定时
    A->>C: HTTPS CreateCommand
    C-->>A: 返回 commandId
    C->>F: MQTT PUBLISH (commands/#)
    F->>F: ParseCommand + 更新状态
    F->>L: PWM / ADC
    F->>C: PUBLISH commands/response/request_id=...
    C-->>F: 路由确认
```

## Android 模块

### `MainActivity`

- 绑定布局中的按钮、SeekBar、Switch 和定时输入框；
- 维护当前 RGB 三个通道值；
- 对定时秒数做输入校验（1–86400）；
- 通过 `CloudController.Callback` 在主线程显示 Toast。

### `CloudController`

- 负责构造四类命令的参数；
- 使用 `BasicCredentials` + `IoTDAClient` 调用 `createCommand`；
- 在单独线程中发起网络请求，避免阻塞 UI 线程；
- 环境值从 `BuildConfig` 读取，而 `BuildConfig` 在构建时由未跟踪的 `local.properties` 或同名环境变量填充。

`CloudController` 中的参数构造函数是包级可见的纯函数，方便在 JVM 单元测试中验证，不需要连网或真实云资源。

## 固件模块

固件只有一个业务文件 `smart_light_entry.c`，入口是 `SYS_RUN(mqttDemoEntry)`。

### 启动与连接

1. `mqttDemoTask` 初始化 RGB 三路 GPIO/PWM，连接 Wi-Fi。
2. 循环创建 TCP socket，连接 IoTDA 的 1883 端口；域名通过 `gethostbyname` 解析。
3. 手工拼装 MQTT CONNECT，发送后检查 CONNACK 的返回码。
4. 发送 SUBSCRIBE 订阅 `$oc/devices/{device_id}/sys/commands/#`。
5. 设置 50 ms 的接收超时，进入主循环。

### 主循环

每轮循环大致执行：

```text
recv（可能超时）
  └─ 收到 PUBLISH：解析主题与载荷 → ParseCommand → 必要时 PUBACK / 命令响应
AUTO 模式：读 ADC 通道 4，比较 800 / 1200 两个阈值
倒计时不为 0：递减，到 0 时执行目标动作
灯状态变化：UpdateLightHardware 刷新三路 PWM
每 300 轮：发送 MQTT PINGREQ
osDelay(10)
```

断开或 socket 错误时退出内层循环，关闭 socket，延时后重新建连。

### 命令解析

`ParseCommand` 不引入 JSON 库，使用 `strstr` 查找命令名和字段，`ExtractInt` 读取整数字段。这种写法依赖固定的字段顺序，但代码体积小、容易在资源受限的 MCU 上理解。协议细节见 [设备侧协议](device-protocol.md)。

### PWM 状态刷新

`UpdateLightHardware` 在每次灯效变化时先停止三路 PWM，再按当前开关与 RGB 值重新启动。这样处理是为了避开部分 Hi3861 PWM 驱动在运行中直接改占空比时出现的卡死问题。RGB 值限制为 1–99。

## 关键设计取舍

| 取舍 | 当前选择 | 影响 |
| --- | --- | --- |
| MQTT 实现 | 应用内手写最小 MQTT 3.1.1 报文 | 依赖少、覆盖 CONNECT/SUBSCRIBE/PUBLISH/PING，但没有完整协议库的健壮性 |
| 命令解析 | 字符串查找 | 简单直接，难处理字段顺序变化、转义和嵌套 JSON |
| 收包 | 单次 `recv` + 512 字节缓冲 | 对短命令足够，弱网和长报文需要缓冲重组 |
| 安全传输 | 1883 明文 | 课程环境易调试，公网部署应改用 TLS |
| 凭据存储 | 本地未跟踪文件 | 不进入 Git；Android 端仍是可直接提取的构建常量，正式产品应改用后端或短期令牌 |
| 设备状态 | 只回命令响应 | 云端可知道命令已被处理，但 App 不展示设备真实灯态 |

## 后续可扩展方向

1. 在固件中增加属性上报，把当前开关、颜色、模式、传感器值发布到 IoTDA，并在 App 展示。
2. 把主循环改成事件驱动，加入 MQTT 报文重组和更严格的长度检查。
3. 使用 `osTimer` 或基于系统 tick 的截止时间替代循环计数，提升定时精度。
4. 通过后端服务调用 IoTDA，避免把永久 AK/SK 放进 APK。
5. 增加设备离线提示、命令超时与重试，并补充真实硬件在环测试。
