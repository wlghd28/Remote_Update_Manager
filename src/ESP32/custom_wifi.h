#ifndef _CUSTOM_WIFI
#define _CUSTOM_WIFI

#include <WiFi.h>

class WiFiClient;
class IPAddress;
class Custom_WiFi
{
public:
    typedef enum
    {
        WIFI_CMD_NONE = 0x00, 
        WIFI_CMD_GET_RSSI,
        WIFI_CMD_SEARCH_WIFI,
        WIFI_CMD_SEARCH_HOST,
        WIFI_CMD_LEN
    }WIFI_CMD;

public:
    Custom_WiFi();
    ~Custom_WiFi();

private:
    static Custom_WiFi* m_instance;
    WiFiClient* m_pWiFiClient;
    IPAddress m_WiFiserverIP;
    uint16_t m_WiFiserverPort;

    uint16_t  m_ThreadCmd_WiFi;
    uint8_t m_State_WiFi;
    uint8_t m_RSSI_WiFi;

public:
    void Init();
    void OnThread_WiFi();
    void SetCmd_WiFi(uint16_t cmd);
    void ScanWiFi();
    void ScanHost();
    uint8_t GetRSSILevelWiFi();

    WiFiClient* getpWiFiClient();
    IPAddress getWiFiserverIP();
    uint16_t getWiFiserverPort();
    uint8_t getState_WiFi();
    uint8_t getRSSI_WiFi();
    void SetpWiFiClient(WiFiClient* socket);
    void SetNetworkInfo(IPAddress IP, uint16_t port);
    void SetState_WiFi(uint8_t state);

    static void handleEvent(WiFiEvent_t event);
};

extern Custom_WiFi *g_custom_wifi;
#endif