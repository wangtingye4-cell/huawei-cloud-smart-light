# 设备侧协议

## 主题

| 方向 | 主题 | 说明 |
| --- | --- | --- |
| 设备订阅 | `$oc/devices/{device_id}/sys/commands/#` | 接收平台下发的命令 |
| 设备发布 | `$oc/devices/{device_id}/sys/commands/response/request_id={request_id}` | 返回命令执行结果 |
| 设备发布 | `$oc/devices/{device_id}/sys/messages/up` | 预留的透传消息主题；当前固件未使用 |

`request_id` 从收到的命令主题中提取，固件原样拼进响应主题。响应载荷固定为：

```json
{"result_code":0}
```

## 命令模型

Android 端调用 `CreateCommand` 时使用：

- `service_id`: `environment`
- `command_name`: 下表四种之一
- `paras`: 下表对应参数

| 命令 | 参数示例 | 固件状态变化 |
| --- | --- | --- |
| `ON_OFF` | `{"value":"ON"}` | 开灯，模式切为手动 |
| `ON_OFF` | `{"value":"OFF"}` | 关灯，模式切为手动 |
| `SET_COLOR` | `{"r":65,"g":39,"b":8}` | 更新 RGB 并开灯 |
| `SET_MODE` | `{"mode":"AUTO"}` | 进入光敏自动模式 |
| `SET_MODE` | `{"mode":"MANUAL"}` | 进入手动模式 |
| `SET_TIMER` | `{"time":5,"action":"ON"}` | 约 5 秒后开灯，并退出自动模式 |
| `SET_TIMER` | `{"time":5,"action":"OFF"}` | 约 5 秒后关灯，并退出自动模式 |

平台下发给设备的消息会在参数外再包一层命令元数据（包含 `service_id`、`command_name`、`paras` 等）。固件通过文本查找识别命令名、`"ON"` / `"OFF"` / `"AUTO"` / `"MANUAL"` 和整数字段，因此不依赖元数据字段的排列顺序。

## 参数约束

- `r` / `g` / `b`：客户端取值 1–99。固件也会把收到的值夹到 1–99，避免 PWM 在 0 或 100 占空比处无法重启。
- `time`：正数秒。界面限制为 1–86400；固件没有上限校验，实际精度受主循环影响。
- `action`：`ON` 或 `OFF`；不是这两个值时，固件默认按 `OFF` 处理。
- `mode`：`AUTO` 或 `MANUAL`；其他值不改变模式。
- 命令不存在“取消定时”的专用指令；当前只能等待倒计时结束或重新下发新的定时。

## 自动模式

`AUTO` 模式下，固件每轮循环读取光敏传感器 ADC 通道 4：

- `adc_val > 1200` 且当前关灯：开灯；
- `adc_val < 800` 且当前开灯：关灯；
- 800–1200 之间保持原状态，形成简单的回差。

具体亮/暗方向取决于模块分压接法，需要结合实际板子确认。

## 定时实现

`SET_TIMER` 把秒数乘以 10 保存为 tick，主循环每轮减一。由于每轮包含 50 ms 的 socket 接收超时和调度延时，实际持续时间会比设定值略长。当前实现属于课程演示级别，不适合精确计时。

## MQTT 使用范围

固件使用 MQTT 3.1.1 的最小子集：

- CONNECT（clean session、用户名密码认证、keepalive 60 秒）；
- SUBSCRIBE（QoS 0，命令通配符主题）；
- 接收 PUBLISH，遇到 QoS 1 时回 PUBACK；
- 发布命令响应（QoS 0）；
- 每 300 轮发送 PINGREQ。

没有实现遗嘱消息、TLS、QoS 2、会话恢复和完整的重传队列。
