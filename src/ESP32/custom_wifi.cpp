#include "custom_wifi.h"
#include "custom_ui.h"
#include "define_public.h"
#include <ESP32Ping.h>
#include <HardwareSerial.h>

Custom_WiFi* Custom_WiFi::m_instance = nullptr;

void Custom_WiFi::handleEvent(WiFiEvent_t event)
{
    if(m_instance == nullptr) return;

    switch(event)
    {
        case ARDUINO_EVENT_WIFI_STA_CONNECTED:
            m_instance->SetState_WiFi(ARDUINO_EVENT_WIFI_STA_CONNECTED);
            Serial.println("CONNECTED");
            break;

        case ARDUINO_EVENT_WIFI_STA_DISCONNECTED:
            m_instance->SetState_WiFi(ARDUINO_EVENT_WIFI_STA_DISCONNECTED);
            Serial.println("DISCONNECTED");
            break;

        case ARDUINO_EVENT_WIFI_STA_GOT_IP:
            //m_instance->SetState_WiFi(ARDUINO_EVENT_WIFI_STA_GOT_IP);
            Serial.println("GOT IP");
            break;
    }
}

Custom_WiFi::Custom_WiFi()
    : m_pWiFiClient(nullptr),
      m_WiFiserverIP(0, 0, 0, 0),
      m_WiFiserverPort(8010),
      m_ThreadCmd_WiFi(0),
      m_State_WiFi(0),
      m_RSSI_WiFi(0)
{
    Init();
}

Custom_WiFi::~Custom_WiFi()
{
    if(m_pWiFiClient) {
        delete m_pWiFiClient;
    }
}

void Custom_WiFi::Init()
{
    m_instance = this;
    bool isconnected = false;
    uint8_t cnt_connect = 0;

    WiFi.mode(WIFI_STA);
    WiFi.setSleep(false);        // Bluetooth 동시에 사용하려면 반드시 true
    WiFi.setAutoReconnect(true);
    //WiFi.setTxPower(WIFI_POWER_8_5dBm);
    //WiFi.begin("Gaon_cell_2.4G", "gcell1804@");
    WiFi.onEvent(handleEvent, ARDUINO_EVENT_MAX);
    WiFi.begin(g_config_load.wifi.ssid, g_config_load.wifi.pwd);
    
    while (cnt_connect++ < 10)
    {
        if(WiFi.status() == WL_CONNECTED){
            isconnected = true;
            break;
        }
        delay(1000);
        Serial.print(".");
    }

    if(isconnected){
        Serial.println("Connected");
        Serial.print("IP Address:");
        Serial.println(WiFi.localIP());
        m_pWiFiClient = new WiFiClient();
        //m_pWiFiClient->setTimeout(1000);
        SetNetworkInfo(IPAddress(g_config_load.wifi.ServerIP), 8010);
        m_ThreadCmd_WiFi = WIFI_CMD::WIFI_CMD_GET_RSSI;
    }
}

void Custom_WiFi::OnThread_WiFi()
{
    switch(m_ThreadCmd_WiFi)
    {
    case WIFI_CMD_GET_RSSI:
        if(m_State_WiFi == ARDUINO_EVENT_WIFI_STA_GOT_IP)
            m_RSSI_WiFi = WiFi.RSSI();
        break;
    case WIFI_CMD_SEARCH_WIFI:
        ScanWiFi();
        m_ThreadCmd_WiFi = WIFI_CMD_NONE;
        break;

    case WIFI_CMD_SEARCH_HOST:
        ScanHost();
        m_ThreadCmd_WiFi = WIFI_CMD_NONE;
        break;
    default:
        break;
    }
}

void Custom_WiFi::SetCmd_WiFi(uint16_t cmd)
{
    m_ThreadCmd_WiFi = cmd;
}

void Custom_WiFi::ScanWiFi()
{
    String options = "";
    int num = WiFi.scanNetworks();
    Serial.println(num);
    for (int i = 0; i < num; i++) {
        options += (WiFi.SSID(i) + "\n");
        // Serial.printf("%d: %s (%ddBm) %s\n",
        //                 i + 1,
        //                 WiFi.SSID(i).c_str(),
        //                 WiFi.RSSI(i),
        //                 WiFi.encryptionType(i) == WIFI_AUTH_OPEN ? "Open" : "Secured");
        vTaskDelay(10);
    }
    //g_custom_ui->SetOptionsWiFiID(options);
    //g_custom_ui->SetCUICmd_MainLoop(static_cast<uint16_t>(Custom_UI::CUI_CMD::CUI_CMD_SEARCH_WIFI));
}

void Custom_WiFi::ScanHost()
{
    if(WiFi.status() != WL_CONNECTED) return;
    String options = "";

    // 내 서브넷 확인
    IPAddress ip = WiFi.localIP();

    for (int i = 1; i <= 254; i++) {
        IPAddress target(ip[0], ip[1], ip[2], i);
        if (target == ip) continue; // 자기 자신의 IP는 제외
        // ping 1회 시도
        if (Ping.ping(target, 1)) {
            Serial.print("[FOUND HOST] ");
            Serial.println(target);
            options += (target.toString() + "\n");
        }
        vTaskDelay(10);  // WiFi 충돌 방지 (필수)
    }

    Serial.println(options);
    //g_custom_ui->SetOptionsHostIP(options);
    //g_custom_ui->SetCUICmd_MainLoop(static_cast<uint16_t>(Custom_UI::CUI_CMD::CUI_CMD_SEARCH_HOST));
}

uint8_t Custom_WiFi::GetRSSILevelWiFi()
{
    int8_t rssi = m_RSSI_WiFi;

    if (rssi >= -50) return 4;
    else if (rssi >= -60) return 3;
    else if (rssi >= -70) return 2;
    else if (rssi >= -80) return 1;
    else return 0;
}

WiFiClient* Custom_WiFi::getpWiFiClient()
{
    return m_pWiFiClient;
}

IPAddress Custom_WiFi::getWiFiserverIP()
{
    return m_WiFiserverIP;
}

uint16_t Custom_WiFi::getWiFiserverPort()
{
    return m_WiFiserverPort;
}

uint8_t Custom_WiFi::getState_WiFi()
{
    return m_State_WiFi;
}

uint8_t Custom_WiFi::getRSSI_WiFi()
{
    return m_RSSI_WiFi;
}

void Custom_WiFi::SetpWiFiClient(WiFiClient* socket)
{
    m_pWiFiClient = socket;
}

void Custom_WiFi::SetNetworkInfo(IPAddress IP, uint16_t port)
{
    m_WiFiserverIP = IP;
    m_WiFiserverPort = port;
}

void Custom_WiFi::SetState_WiFi(uint8_t state)
{
    m_State_WiFi = state;
}