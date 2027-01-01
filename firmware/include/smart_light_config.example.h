#ifndef SMART_LIGHT_CONFIG_H
#define SMART_LIGHT_CONFIG_H

/*
 * Copy this file to smart_light_config.h in the same directory and fill in
 * values for your own Huawei Cloud IoTDA instance and Wi-Fi network.
 * smart_light_config.h is ignored by Git and must never be committed.
 */

#define SMART_LIGHT_WIFI_SSID "replace-with-wifi-ssid"
#define SMART_LIGHT_WIFI_PSK "replace-with-wifi-password"

#define SMART_LIGHT_MQTT_HOST "replace-with-instance-id.st1.iotda-device.cn-north-4.myhuaweicloud.com"
#define SMART_LIGHT_MQTT_PORT 1883

/* Huawei Cloud IoTDA MQTT credentials for the registered device. */
#define SMART_LIGHT_MQTT_USERNAME "replace-with-device-id"
#define SMART_LIGHT_MQTT_CLIENT_ID "replace-with-device-id_0_0_yyyyMMddHH"
#define SMART_LIGHT_MQTT_PASSWORD "replace-with-mqtt-password"

#endif /* SMART_LIGHT_CONFIG_H */
