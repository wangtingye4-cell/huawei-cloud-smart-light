import java.util.Properties

plugins {
    alias(libs.plugins.android.application)
}

val localProperties = Properties().apply {
    val file = rootProject.file("local.properties")
    if (file.exists()) {
        file.inputStream().use { load(it) }
    }
}

fun configValue(name: String): String {
    return (localProperties.getProperty(name) ?: System.getenv(name) ?: "")
        .trim()
        .replace("\\", "\\\\")
        .replace("\"", "\\\"")
}

android {
    namespace = "com.example.smartlight"
    compileSdk {
        version = release(37)
    }

    defaultConfig {
        applicationId = "com.example.smartlight"
        minSdk = 24
        targetSdk = 37
        versionCode = 1
        versionName = "1.0.0"

        buildConfigField("String", "IOTDA_ENDPOINT", "\"${configValue("HUAWEI_IOTDA_ENDPOINT")}\"")
        buildConfigField("String", "IOTDA_PROJECT_ID", "\"${configValue("HUAWEI_IOTDA_PROJECT_ID")}\"")
        buildConfigField("String", "IOTDA_REGION", "\"${configValue("HUAWEI_IOTDA_REGION")}\"")
        buildConfigField("String", "IOTDA_DEVICE_ID", "\"${configValue("HUAWEI_IOTDA_DEVICE_ID")}\"")
        buildConfigField("String", "IOTDA_AK", "\"${configValue("HUAWEI_IOTDA_AK")}\"")
        buildConfigField("String", "IOTDA_SK", "\"${configValue("HUAWEI_IOTDA_SK")}\"")
    }

    buildTypes {
        release {
            optimization {
                enable = true
                packageScope = setOf("androidx.**", "kotlin.**", "kotlinx.**")
            }
        }
    }

    buildFeatures {
        buildConfig = true
    }

    compileOptions {
        sourceCompatibility = JavaVersion.VERSION_11
        targetCompatibility = JavaVersion.VERSION_11
    }
}

dependencies {
    implementation(libs.activity.ktx)
    implementation(libs.appcompat)
    implementation(libs.constraintlayout)
    implementation(libs.material)
    implementation("com.huaweicloud.sdk:huaweicloud-sdk-core:3.1.9")
    implementation("com.huaweicloud.sdk:huaweicloud-sdk-iotda:3.1.9")

    testImplementation(libs.junit)
}
