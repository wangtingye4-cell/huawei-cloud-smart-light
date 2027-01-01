#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include "ohos_init.h"
#include "cmsis_os2.h"
#include "wifi_connector.h"
#include "iot_gpio.h"
#include "hi_io.h"
#include "iot_pwm.h"
#include "hi_pwm.h"
#include "hi_adc.h"
#include "lwip/sockets.h"
#include "lwip/netdb.h"
#include "smart_light_config.h"

#define PARAM_HOTSPOT_TYPE WIFI_SEC_TYPE_PSK

#define RED_LED_PIN_NAME      HI_IO_NAME_GPIO_10
#define RED_LED_PIN_FUNCTION  HI_IO_FUNC_GPIO_10_PWM1_OUT
#define GREEN_LED_PIN_NAME    HI_IO_NAME_GPIO_11
#define GREEN_LED_PIN_FUNCTION HI_IO_FUNC_GPIO_11_PWM2_OUT
#define BLUE_LED_PIN_NAME     HI_IO_NAME_GPIO_12
#define BLUE_LED_PIN_FUNCTION  HI_IO_FUNC_GPIO_12_PWM3_OUT

static int g_light_on = 0;
static int g_r = 65, g_g = 39, g_b = 8;
static int g_mode = 0;
static int g_timer_action_on = 0;
static int g_last_light_on = -1;
static int g_timer_remaining_ticks = 0;

static void HardwareInit(void) {
    IoTGpioInit(RED_LED_PIN_NAME);
    IoTGpioInit(GREEN_LED_PIN_NAME);
    IoTGpioInit(BLUE_LED_PIN_NAME);
    hi_io_set_func(RED_LED_PIN_NAME, RED_LED_PIN_FUNCTION);
    hi_io_set_func(GREEN_LED_PIN_NAME, GREEN_LED_PIN_FUNCTION);
    hi_io_set_func(BLUE_LED_PIN_NAME, BLUE_LED_PIN_FUNCTION);
    IoTGpioSetDir(RED_LED_PIN_NAME, IOT_GPIO_DIR_OUT);
    IoTGpioSetDir(GREEN_LED_PIN_NAME, IOT_GPIO_DIR_OUT);
    IoTGpioSetDir(BLUE_LED_PIN_NAME, IOT_GPIO_DIR_OUT);
    IoTPwmInit(HI_PWM_PORT_PWM1);
    IoTPwmInit(HI_PWM_PORT_PWM2);
    IoTPwmInit(HI_PWM_PORT_PWM3);

    IoTGpioInit(HI_IO_NAME_GPIO_9);
    hi_io_set_func(HI_IO_NAME_GPIO_9, HI_IO_FUNC_GPIO_9_GPIO);

    IoTPwmStop(HI_PWM_PORT_PWM1);
    IoTPwmStop(HI_PWM_PORT_PWM2);
    IoTPwmStop(HI_PWM_PORT_PWM3);
}

// 【解决调色死锁】改颜色前必须先停止 PWM
static void UpdateLightHardware(void) {
    IoTPwmStop(HI_PWM_PORT_PWM1);
    IoTPwmStop(HI_PWM_PORT_PWM2);
    IoTPwmStop(HI_PWM_PORT_PWM3);

    if (g_light_on) {
        int r = g_r < 1 ? 1 : (g_r > 99 ? 99 : g_r);
        int g = g_g < 1 ? 1 : (g_g > 99 ? 99 : g_g);
        int b = g_b < 1 ? 1 : (g_b > 99 ? 99 : g_b);
        IoTPwmStart(HI_PWM_PORT_PWM1, r, 4000);
        IoTPwmStart(HI_PWM_PORT_PWM2, g, 4000);
        IoTPwmStart(HI_PWM_PORT_PWM3, b, 4000);
    }
}

static int ExtractInt(const char *json, const char *key) {
    char search_key[32];
    sprintf(search_key, "\"%s\":", key);
    char *ptr = strstr(json, search_key);
    if (ptr) {
        ptr += strlen(search_key);
        while (*ptr == ' ' || *ptr == '\"') ptr++;
        return atoi(ptr);
    }
    return -1;
}

static void ParseCommand(const char *payload) {
    printf("[CMD] Parsing: %s\n", payload);

    if (strstr(payload, "ON_OFF")) {
        if (strstr(payload, "\"ON\"")) { g_light_on = 1; g_mode = 0; }
        else if (strstr(payload, "\"OFF\"")) { g_light_on = 0; g_mode = 0; }
    }
    else if (strstr(payload, "SET_COLOR")) {
        int r = ExtractInt(payload, "r");
        int g = ExtractInt(payload, "g");
        int b = ExtractInt(payload, "b");
        if (r >= 0) g_r = r;
        if (g >= 0) g_g = g;
        if (b >= 0) g_b = b;
        g_light_on = 1;
        g_last_light_on = -1; // 强制刷新
    }
    else if (strstr(payload, "SET_MODE")) {
        if (strstr(payload, "\"AUTO\"")) g_mode = 1;
        else if (strstr(payload, "\"MANUAL\"")) g_mode = 0;
    }
    else if (strstr(payload, "SET_TIMER")) {
        int sec = ExtractInt(payload, "time");
        if (sec > 0) {
            g_timer_remaining_ticks = sec * 10; // 1秒 = 10个100ms
            if (strstr(payload, "\"ON\"")) g_timer_action_on = 1;
            else if (strstr(payload, "\"OFF\"")) g_timer_action_on = 0;
        }
    }
}

static int encode_length(unsigned char *buf, int length) {
    int i = 0;
    do {
        unsigned char d = length % 128;
        length /= 128;
        if (length > 0) d |= 0x80;
        buf[i++] = d;
    } while (length > 0);
    return i;
}

static void mqttDemoTask(void *arg) {
    (void)arg;
    static WifiDeviceConfig config = {0};
    strcpy(config.ssid, SMART_LIGHT_WIFI_SSID);
    strcpy(config.preSharedKey, SMART_LIGHT_WIFI_PSK);
    config.securityType = PARAM_HOTSPOT_TYPE;

    HardwareInit();
    osDelay(10);
    ConnectToHotspot(&config);
    osDelay(20);

    while (1) {
        int sock = socket(AF_INET, SOCK_STREAM, 0);
        if (sock < 0) { osDelay(100); continue; }

        struct sockaddr_in server_addr;
        struct hostent *he;
        memset(&server_addr, 0, sizeof(server_addr));
        server_addr.sin_family = AF_INET;
        server_addr.sin_port = htons(SMART_LIGHT_MQTT_PORT);
        server_addr.sin_addr.s_addr = inet_addr(SMART_LIGHT_MQTT_HOST);

        if (server_addr.sin_addr.s_addr == INADDR_NONE) {
            he = gethostbyname(SMART_LIGHT_MQTT_HOST);
            if (!he) { close(sock); osDelay(100); continue; }
            memcpy(&server_addr.sin_addr, he->h_addr_list[0], he->h_length);
        }

        if (connect(sock, (struct sockaddr*)&server_addr, sizeof(server_addr)) < 0) {
            close(sock); osDelay(100); continue;
        }

        unsigned char packet[512];
        int i = 0, len_c = strlen(SMART_LIGHT_MQTT_CLIENT_ID), len_u = strlen(SMART_LIGHT_MQTT_USERNAME), len_p = strlen(SMART_LIGHT_MQTT_PASSWORD);
        int rem_len = 10 + (2 + len_c) + (2 + len_u) + (2 + len_p);

        packet[i++] = 0x10; i += encode_length(&packet[i], rem_len);
        packet[i++] = 0x00; packet[i++] = 0x04;
        packet[i++] = 'M'; packet[i++] = 'Q'; packet[i++] = 'T'; packet[i++] = 'T';
        packet[i++] = 0x04; packet[i++] = 0xC2; packet[i++] = 0x00; packet[i++] = 0x3C;
        packet[i++] = (len_c >> 8) & 0xFF; packet[i++] = len_c & 0xFF;
        memcpy(&packet[i], SMART_LIGHT_MQTT_CLIENT_ID, len_c); i += len_c;
        packet[i++] = (len_u >> 8) & 0xFF; packet[i++] = len_u & 0xFF;
        memcpy(&packet[i], SMART_LIGHT_MQTT_USERNAME, len_u); i += len_u;
        packet[i++] = (len_p >> 8) & 0xFF; packet[i++] = len_p & 0xFF;
        memcpy(&packet[i], SMART_LIGHT_MQTT_PASSWORD, len_p); i += len_p;
        send(sock, packet, i, 0);

        unsigned char connack[4];
        int ret = recv(sock, connack, sizeof(connack), 0);
        if (ret != 4 || connack[0] != 0x20 || connack[3] != 0x00) {
            close(sock); osDelay(100); continue;
        }

        char sub_topic[128];
        snprintf(sub_topic, sizeof(sub_topic), "$oc/devices/%s/sys/commands/#", SMART_LIGHT_MQTT_USERNAME);
        int t_len = strlen(sub_topic);
        unsigned char sub_packet[256];
        int j = 0;
        sub_packet[j++] = 0x82; sub_packet[j++] = 2 + 2 + t_len + 1;
        sub_packet[j++] = 0x00; sub_packet[j++] = 0x01;
        sub_packet[j++] = (t_len >> 8) & 0xFF; sub_packet[j++] = t_len & 0xFF;
        memcpy(&sub_packet[j], sub_topic, t_len); j += t_len;
        sub_packet[j++] = 0x00;
        send(sock, sub_packet, j, 0);
        printf("[MQTT] Waiting for commands...\n");

        struct timeval tv = {0, 50000}; // 50ms超时
        setsockopt(sock, SOL_SOCKET, SO_RCVTIMEO, (const char*)&tv, sizeof(tv));
        int ping_timer = 0, is_connected = 1;

        while (is_connected) {
            unsigned char buf[512];
            int len = recv(sock, buf, sizeof(buf), 0);

            if (len > 0) {
                if ((buf[0] & 0xF0) == 0x30) {
                    int qos = (buf[0] & 0x06) >> 1;
                    int pos = 1;
                    while (buf[pos] & 0x80) pos++; pos++;
                    int topic_len = (buf[pos] << 8) | buf[pos+1];
                    pos += 2;
                    char topic[256] = {0};
                    memcpy(topic, &buf[pos], topic_len);
                    pos += topic_len;

                    if (qos == 1) {
                        uint16_t pid = (buf[pos] << 8) | buf[pos+1];
                        pos += 2;
                        unsigned char puback[4] = {0x40, 0x02, (pid >> 8) & 0xFF, pid & 0xFF};
                        send(sock, puback, 4, 0);
                    }

                    char payload[256] = {0};
                    int payload_len = len - pos;
                    if (payload_len > 0 && payload_len < sizeof(payload)) {
                        memcpy(payload, &buf[pos], payload_len);
                        ParseCommand(payload);

                        char *req_ptr = strstr(topic, "request_id=");
                        if (req_ptr) {
                            req_ptr += 11;
                            char clean_req_id[64] = {0};
                            int r_len = 0;
                            while (req_ptr[r_len] != '\0' && req_ptr[r_len] != '\r' && req_ptr[r_len] != '\n') {
                                clean_req_id[r_len] = req_ptr[r_len];
                                r_len++;
                            }
                            char res_topic[256], res_payload[128] = "{\"result_code\":0}";
                            snprintf(res_topic, sizeof(res_topic), "$oc/devices/%s/sys/commands/response/request_id=%s", SMART_LIGHT_MQTT_USERNAME, clean_req_id);
                            int ri = 0, rlt = strlen(res_topic), rlp = strlen(res_payload);
                            unsigned char rp[512];
                            rp[ri++] = 0x30; ri += encode_length(&rp[ri], 2 + rlt + rlp);
                            rp[ri++] = (rlt >> 8) & 0xFF; rp[ri++] = rlt & 0xFF;
                            memcpy(&rp[ri], res_topic, rlt); ri += rlt;
                            memcpy(&rp[ri], res_payload, rlp); ri += rlp;
                            send(sock, rp, ri, 0);
                        }
                    }
                }
            } else if (len < 0 && errno != EAGAIN && errno != EWOULDBLOCK) {
                is_connected = 0;
            } else if (len == 0) {
                is_connected = 0;
            }
            if (!is_connected) break;

            if (g_mode == 1) {
                unsigned short adc_val = 0;
                if (hi_adc_read(4, &adc_val, HI_ADC_EQU_MODEL_1, HI_ADC_CUR_BAIS_DEFAULT, 0) == HI_ERR_SUCCESS) {
                    if (adc_val > 1200 && g_light_on == 0) g_light_on = 1;
                    else if (adc_val < 800 && g_light_on == 1) g_light_on = 0;
                }
            }

            if (g_timer_remaining_ticks > 0) {
                g_timer_remaining_ticks--;
                if (g_timer_remaining_ticks == 0) {
                    g_light_on = g_timer_action_on;
                    g_mode = 0;
                    printf("[TIMER] Triggered!\n");
                }
            }

            if (g_light_on != g_last_light_on) {
                UpdateLightHardware();
                g_last_light_on = g_light_on;
            }

            ping_timer++;
            if (ping_timer >= 300) {
                unsigned char ping[2] = {0xC0, 0x00};
                send(sock, ping, 2, 0);
                ping_timer = 0;
            }
            osDelay(10); // 每次循环间隔 100ms
        }
        close(sock);
        osDelay(100);
    }
}

static void mqttDemoEntry(void) {
    osThreadAttr_t task_attr = {0};
    task_attr.name = "mqttDemoTask";
    task_attr.stack_size = 20480;
    task_attr.priority = osPriorityNormal;
    osThreadNew(mqttDemoTask, NULL, &task_attr);
}
SYS_RUN(mqttDemoEntry);
