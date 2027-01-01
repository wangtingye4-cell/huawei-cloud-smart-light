#include <stdio.h>
#include <string.h>
#include "cmsis_os2.h"
#include "wifi_device.h"
#include "lwip/netifapi.h"
#include "lwip/api_shell.h"

static struct netif* g_iface = NULL;
static volatile int g_connected = 0;

static void PrintLinkedInfo(WifiLinkedInfo* info) {
    if (!info) return;
    static char macAddress[32] = {0};
    unsigned char* mac = info->bssid;
    snprintf(macAddress, sizeof(macAddress), "%02X:%02X:%02X:%02X:%02X:%02X", mac[0], mac[1], mac[2], mac[3], mac[4], mac[5]);
    printf("bssid: %s, rssi: %d, connState: %d, reason: %d, ssid: %s\r\n", 
        macAddress, info->rssi, info->connState, info->disconnectedReason, info->ssid);
}

static void OnWifiConnectionChanged(int state, WifiLinkedInfo* info) {
    if (!info) return;
    printf("%s %d, state = %d, info = \r\n", __FUNCTION__, __LINE__, state);
    PrintLinkedInfo(info);
    if (state == WIFI_STATE_AVAILABLE) {
        g_connected = 1;
    } else {
        g_connected = 0;
    }
}

static void OnWifiScanStateChanged(int state, int size) {
    printf("%s %d, state = %X, size = %d\r\n", __FUNCTION__, __LINE__, state, size);
}

static WifiEvent g_defaultWifiEventListener = {
    .OnWifiConnectionChanged = OnWifiConnectionChanged,
    .OnWifiScanStateChanged = OnWifiScanStateChanged
};

int ConnectToHotspot(WifiDeviceConfig* apConfig) {
    WifiErrorCode errCode;
    int netId = -1;

    errCode = RegisterWifiEvent(&g_defaultWifiEventListener);
    printf("RegisterWifiEvent: %d\r\n", errCode);

    errCode = EnableWifi();
    printf("EnableWifi: %d\r\n", errCode);

    errCode = AddDeviceConfig(apConfig, &netId);
    printf("AddDeviceConfig: %d, netId: %d\r\n", errCode, netId);

    g_connected = 0;
    errCode = ConnectTo(netId);
    printf("ConnectTo(%d): %d\r\n", netId, errCode);

    while (!g_connected) {
        osDelay(10);
    }
    printf("g_connected: %d\r\n", g_connected);

    g_iface = netifapi_netif_find("wlan0");
    if (g_iface) {
        err_t ret = 0;
        char* hostname = "hispark";
        ret = netifapi_set_hostname(g_iface, hostname, strlen(hostname));
        printf("netifapi_set_hostname: %d\r\n", ret);

        ret = netifapi_dhcp_start(g_iface);
        printf("netifapi_dhcp_start: %d\r\n", ret);

        // 核心修改：轮询等待 DHCP 服务器分配 IP (最多等 10 秒)
        ip4_addr_t ip = {0};
        ip4_addr_t netmask = {0};
        ip4_addr_t gw = {0};
        int timeout = 100; 
        while (timeout > 0) {
            osDelay(10); // 每次等 100ms
            netifapi_netif_get_addr(g_iface, &ip, &netmask, &gw);
            if (ip.addr != 0) {
                break; // 拿到 IP 了，退出循环
            }
            timeout--;
        }

        if (ip.addr != 0) {
            printf("DHCP Success! ip = %s\r\n", ipaddr_ntoa(&ip));
            printf("netmask = %s\r\n", ipaddr_ntoa(&netmask));
            printf("gw = %s\r\n", ipaddr_ntoa(&gw));
        } else {
            printf("DHCP Failed! Timeout waiting for IP.\r\n");
            return -1; // 拿不到 IP，直接返回错误
        }
    } else {
        printf("netifapi_netif_find failed!\r\n");
        return -1;
    }
    return netId;
}

void DisconnectWithHotspot(int netId) {
    if (g_iface) {
        err_t ret = netifapi_dhcp_stop(g_iface);
        printf("netifapi_dhcp_stop: %d\r\n", ret);
    }
    WifiErrorCode errCode = Disconnect();
    printf("Disconnect: %d\r\n", errCode);

    errCode = UnRegisterWifiEvent(&g_defaultWifiEventListener);
    printf("UnRegisterWifiEvent: %d\r\n", errCode);

    RemoveDevice(netId);
    printf("RemoveDevice done.\r\n");

    errCode = DisableWifi();
    printf("DisableWifi: %d\r\n", errCode);
}
