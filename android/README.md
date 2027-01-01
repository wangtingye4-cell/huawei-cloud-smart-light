# Android 客户端

Java + Android Studio 工程，通过华为云 IoTDA Java SDK 向指定设备下发命令。

## 配置

在 `android/` 目录复制模板：

```bash
cp local.properties.example local.properties
```

填写 IoTDA 应用接入地址、项目 ID、区域、设备 ID、IAM AK/SK。`local.properties` 被 `.gitignore` 忽略，不会被提交；也可以把同名配置放到环境变量中。

配置项说明见 [云端与本地配置](../docs/setup.md)。

## 构建与测试

```bash
./gradlew testDebugUnitTest assembleDebug
```

Windows 使用 `.\gradlew.bat`。要求本机已安装 Android SDK，并让 Gradle 能找到 JDK（Android Studio 自带的 JDK 即可）。

- Debug APK：`app/build/outputs/apk/debug/app-debug.apk`
- 单元测试报告：`app/build/reports/tests/testDebugUnitTest/index.html`

## 代码索引

| 文件 | 作用 |
| --- | --- |
| `app/src/main/java/com/example/smartlight/MainActivity.java` | 界面交互、颜色滑条、定时输入校验、Toast 提示 |
| `app/src/main/java/com/example/smartlight/CloudController.java` | 四类命令参数构造、IoTDA SDK 调用、结果回调 |
| `app/src/test/java/com/example/smartlight/CloudControllerTest.java` | 命令参数纯函数单元测试 |
| `app/src/main/res/layout/activity_main.xml` | 深色半透明卡片布局 |

当前包名 `com.example.smartlight` 是演示工程占位命名；发布到应用商店前应换成你自己的域名或 GitHub 命名空间。
