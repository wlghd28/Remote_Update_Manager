#include "user.h"
#include "controller.h"
#include "custom_ui.h"
#include "queue.h"
//#include "custom_ble.h"
#include "custom_wifi.h"
#include "lgfx_conf.h"

// Library
#include <stdlib.h>
#include <string.h>
#include <malloc.h>
#include <HardwareSerial.h>
#include <Update.h>

#define SOCKET_ERROR -1

User::User()
    : m_queue(nullptr),
      m_serial(nullptr),
      m_clientID(0),
      m_State_WiFi(0),
      m_OTABuf(nullptr),
      m_UpdateFileSize_Remain(0),
      m_UpdateFilePage_Remain(0),
      m_isUpdating_User(false),
      m_idx_QueueData(0),
      m_STC_Comm_HDLC_Recv_QueueData(nullptr),
      m_CntTimeout_HeartBeat(0)
{
    Init();
}

User::~User()
{
    if(m_queue) heap_caps_free(m_queue);
    if(m_STC_Comm_HDLC_Recv_QueueData) heap_caps_free(m_STC_Comm_HDLC_Recv_QueueData);
}

void User::Init()
{
    void *mem = nullptr;
    mem = heap_caps_malloc(sizeof(Queue), MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
    m_queue = new(mem) Queue();
    m_STC_Comm_HDLC_Recv_QueueData = (STC_COMM_HDLC_RECV *)heap_caps_malloc(sizeof(STC_COMM_HDLC_RECV) * 20, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
    m_eventQueue_ProcessRecvData = xQueueCreate(20, sizeof(uint8_t));
    m_eventQueue_ProcessCmd = xQueueCreate(20, sizeof(uint8_t));

    memset(&m_STC_Comm_HDLC_HeartBeat, 0, sizeof(m_STC_Comm_HDLC_HeartBeat));
    memset(&m_STC_Comm_HDLC_Recv, 0, sizeof(m_STC_Comm_HDLC_Recv));
    memset(&m_STC_Comm_HDLC_Send, 0, sizeof(m_STC_Comm_HDLC_Send));
    memset(&m_STC_Ui_Recv, 0, sizeof(m_STC_Ui_Recv));
    memset(&m_STC_File_Info_Recv, 0, sizeof(m_STC_File_Info_Recv));
    memset(&m_STC_File_Buf_Recv, 0, sizeof(m_STC_File_Buf_Recv));
    memset(&m_STC_File_Ack_Send, 0, sizeof(m_STC_File_Ack_Send));
    m_UpdateFileSize_Remain = 0;
    m_UpdateFilePage_Remain = 0;

    // m_STC_Comm_HDLC_HeartBeat.Frame.Message = (uint8_t *)heap_caps_malloc(FRAME_MAXBUFSIZE * sizeof(uint8_t), MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
    // m_STC_Comm_HDLC_Recv.Frame.Message = (uint8_t *)heap_caps_malloc(FRAME_MAXBUFSIZE * sizeof(uint8_t), MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
    // m_STC_Comm_HDLC_Send.Frame.Message = (uint8_t *)heap_caps_malloc(FRAME_MAXBUFSIZE * sizeof(uint8_t), MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);

    m_State_WiFi = static_cast<uint8_t>(STATE_WIFI::ST_DISCONNECTED);
}

void User::SetCmd(uint8_t cmd)
{
    xQueueSend(m_eventQueue_ProcessCmd, &cmd, portMAX_DELAY);
}

void User::ProcessCmd()
{
    uint16_t cmd;
    if (xQueueReceive(m_eventQueue_ProcessCmd, &cmd, portMAX_DELAY)){
        SendData(cmd);
    }
}

void User::RecvData()
{
    WiFiClient* pWiFiClient = g_custom_wifi->getpWiFiClient();
    IPAddress WiFiCTRLverIP = g_custom_wifi->getWiFiserverIP();
    uint16_t WiFiCTRLverPort = g_custom_wifi->getWiFiserverPort();

    if(!pWiFiClient) return;

    if(WiFi.status() != WL_CONNECTED){
        //Serial.println("disconnected to wifi");
        return;
    }

    uint32_t stateTime = 0;
    uint32_t lastActivity = 0;
    uint32_t retryDelay = 3000;

    while(1)
    {
        switch (m_State_WiFi)
        {
            // =========================
            case static_cast<uint8_t>(STATE_WIFI::ST_DISCONNECTED):
            {
                Serial.println("STATE: DISCONNECTED");
                m_clientID = 0;
                pWiFiClient->stop();
                vTaskDelay(200);   // 중요 (소켓 정리)

                Serial.println("try connect...");

                Serial.printf("largest: %d\n",
                heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL));
                Serial.println();

                //if(heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL) < 20000)
                    //break;

                //Serial.print("Free internal: ");
                //Serial.println(heap_caps_get_free_size(MALLOC_CAP_INTERNAL));
                int ret = pWiFiClient->connect(WiFiCTRLverIP, WiFiCTRLverPort);

                if (ret)
                {
                    m_State_WiFi = static_cast<uint8_t>(STATE_WIFI::ST_CONNECTING);
                    stateTime = millis();
                }
                else
                {
                    Serial.print("connect fail errno=");
                    Serial.println(errno);

                    if (errno == 119 || errno == 118)
                    {
                        Serial.println("network broken -> reconnect WiFi");
                        // WiFi.disconnect(true);
                        // vTaskDelay(1000);
                        // WiFi.mode(WIFI_OFF);           // WiFi 드라이버 내려버림
                        // vTaskDelay(500);
                        // WiFi.mode(WIFI_STA);           // 다시 올림
                        // vTaskDelay(500);

                        Serial.printf("largest: %d\n",
                        heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL));
                        Serial.println();

                        //Serial.print("Free internal: ");
                        //Serial.println(heap_caps_get_free_size(MALLOC_CAP_INTERNAL));
                        //heap_caps_print_heap_info(MALLOC_CAP_INTERNAL);

                        // WiFi.begin(g_config_load.wifi.ssid, g_config_load.wifi.pwd);

                        // uint32_t t = millis();
                        // while (WiFi.status() != WL_CONNECTED)
                        // {
                        //     if (millis() - t > 5000) break;
                        //     vTaskDelay(100);
                        // }

                        vTaskDelay(1000); // 안정화
                    }

                    m_State_WiFi = static_cast<uint8_t>(STATE_WIFI::ST_WAIT);
                    stateTime = millis();
                }
            }
                break;

            // =========================
            case static_cast<uint8_t>(STATE_WIFI::ST_CONNECTING):
            {
                // connect 진행 상태 기다림
                if (pWiFiClient->connected())
                {
                    Serial.println("CONNECTED OK");

                    pWiFiClient->setNoDelay(true);

                    lastActivity = millis();
                    m_State_WiFi = static_cast<uint8_t>(STATE_WIFI::ST_CONNECTED);
                    g_custom_wifi->SetState_WiFi(ARDUINO_EVENT_WIFI_STA_GOT_IP);
                    retryDelay = 3000;
                    break;
                }

                // 
                // handshake timeout
                if (millis() - stateTime > 3000)
                {
                    Serial.println("connect timeout");

                    pWiFiClient->stop();
                    m_State_WiFi = static_cast<uint8_t>(STATE_WIFI::ST_WAIT);
                    stateTime = millis();
                }
            }
                break;

            // =========================
            case static_cast<uint8_t>(STATE_WIFI::ST_CONNECTED):
            {
                // 수신
                while (pWiFiClient->available())
                {
                    uint32_t availsize = pWiFiClient->available();
                    uint8_t buf[256];
                    int len = pWiFiClient->read(buf, min(availsize, sizeof(buf)));
                    for(int i = 0; i < len; i++){
                        m_queue->Insert(buf[i]);
                    }
                    lastActivity = millis();
                    vTaskDelay(1);
                }

                // WiFi 체크
                if (!pWiFiClient->connected() || WiFi.status() != WL_CONNECTED)
                {
                    Serial.println("wifi lost");
                    m_State_WiFi = static_cast<uint8_t>(STATE_WIFI::ST_WAIT);
                    stateTime = millis();
                    break;
                }
            }
                break;       

            // =========================
            case static_cast<uint8_t>(STATE_WIFI::ST_WAIT):
            {
                if (millis() - stateTime > retryDelay)
                {
                    Serial.println("retry...");

                    // backoff 증가
                    retryDelay = min(retryDelay * 2, (uint32_t)10000);

                    m_State_WiFi = static_cast<uint8_t>(STATE_WIFI::ST_DISCONNECTED);
                    g_custom_wifi->SetState_WiFi(ARDUINO_EVENT_WIFI_STA_CONNECTED);
                }
            }
                break;
            
            default: 
                break;
        }

        vTaskDelay(10);
    }
}

int User::SendData(uint8_t cmd)
{
    WiFiClient* pWiFiClient = g_custom_wifi->getpWiFiClient();

    if(!pWiFiClient) return SOCKET_ERROR;
    if(!pWiFiClient->connected()) return SOCKET_ERROR;
    if(!m_clientID) return SOCKET_ERROR;   
    if(m_State_WiFi != static_cast<uint8_t>(STATE_WIFI::ST_CONNECTED)) return SOCKET_ERROR;  

    int iRet = SOCKET_ERROR;

    //if(xSemaphoreTake(g_busMutex, pdMS_TO_TICKS(5000)))
    {
        switch (cmd)
        {
        case EN_CMD_UI::UI_CMD_STATUS:
        {
            uint8_t frame[FRAME_MAXBUFSIZE] = { 0, };
            uint16_t index_frame = 0;
            uint16_t crc = 0;
            size_t size_message = sizeof(uint32_t) + sizeof(uint8_t) + sizeof(STC_UI);
            uint8_t cmd = EN_CMD_UI::UI_CMD_STATUS;

            memset(m_STC_Comm_HDLC_Send.Frame.Message, 0, sizeof(uint8_t) * FRAME_MAXBUFSIZE);
            m_STC_Comm_HDLC_Send.Frame.Start = HDLC_START_BIT;
            //m_STC_Comm_HDLC_Send.Frame.Message = new uint8_t[size_message];
            //memset(m_STC_Comm_HDLC_Send.Frame.Message, 0, size_message);
            memcpy(m_STC_Comm_HDLC_Send.Frame.Message, &m_clientID, sizeof(m_clientID));
            memcpy(m_STC_Comm_HDLC_Send.Frame.Message + sizeof(m_clientID), &cmd, sizeof(cmd));
            memcpy(m_STC_Comm_HDLC_Send.Frame.Message + sizeof(m_clientID) + sizeof(cmd), &m_STC_Ui_Recv, sizeof(STC_UI));
            crc = CalCRC((UINT8*)m_STC_Comm_HDLC_Send.Frame.Message, size_message, CRC_SEED);
            memcpy(&(m_STC_Comm_HDLC_Send.Frame.Crc), &crc, sizeof(crc));
            m_STC_Comm_HDLC_Send.Frame.Stop = HDLC_STOP_BIT;
            ByteStuffing_Frame_MOSI(&m_STC_Comm_HDLC_Send, frame, &index_frame, size_message);

            pWiFiClient->write(reinterpret_cast<char*>(frame), ++index_frame);
            pWiFiClient->flush();
        }
            break;

        case EN_CMD_UI::UI_CMD_VER:
            break;

        case EN_CMD_UI::UI_CMD_FILE_RDY:
        {
            uint8_t frame[FRAME_MAXBUFSIZE] = { 0, };
            uint16_t index_frame = 0;
            uint16_t crc = 0;
            size_t size_message = sizeof(uint32_t) + sizeof(uint8_t) + sizeof(size_t);
            uint8_t cmd = EN_CMD_UI::UI_CMD_FILE_RDY;

            memset(m_STC_Comm_HDLC_Send.Frame.Message, 0, sizeof(uint8_t) * FRAME_MAXBUFSIZE);
            m_STC_Comm_HDLC_Send.Frame.Start = HDLC_START_BIT;
            //m_STC_Comm_HDLC_Send.Frame.Message = new uint8_t[size_message];
            //memset(m_STC_Comm_HDLC_Send.Frame.Message, 0, size_message);
            memcpy(m_STC_Comm_HDLC_Send.Frame.Message, &m_clientID, sizeof(m_clientID));
            memcpy(m_STC_Comm_HDLC_Send.Frame.Message + sizeof(m_clientID), &cmd, sizeof(cmd));
            memcpy(m_STC_Comm_HDLC_Send.Frame.Message + sizeof(m_clientID) + sizeof(cmd), &m_UpdateFilePage_Remain, sizeof(m_UpdateFilePage_Remain));
            crc = CalCRC((UINT8*)m_STC_Comm_HDLC_Send.Frame.Message, size_message, CRC_SEED);
            memcpy(&(m_STC_Comm_HDLC_Send.Frame.Crc), &crc, sizeof(crc));
            m_STC_Comm_HDLC_Send.Frame.Stop = HDLC_STOP_BIT;
            ByteStuffing_Frame_MOSI(&m_STC_Comm_HDLC_Send, frame, &index_frame, size_message);

            pWiFiClient->write(reinterpret_cast<char*>(frame), ++index_frame);
            pWiFiClient->flush();
        }
            break;

        case EN_CMD_UI::UI_CMD_FILE_FINISH:
        {
            uint8_t frame[FRAME_MAXBUFSIZE] = { 0, };
            uint16_t index_frame = 0;
            uint16_t crc = 0;
            size_t size_message = sizeof(uint32_t) + sizeof(uint8_t);
            uint8_t cmd = EN_CMD_UI::UI_CMD_FILE_FINISH;

            memset(m_STC_Comm_HDLC_Send.Frame.Message, 0, sizeof(uint8_t) * FRAME_MAXBUFSIZE);
            m_STC_Comm_HDLC_Send.Frame.Start = HDLC_START_BIT;
            //m_STC_Comm_HDLC_Send.Frame.Message = new uint8_t[size_message];
            //memset(m_STC_Comm_HDLC_Send.Frame.Message, 0, size_message);
            memcpy(m_STC_Comm_HDLC_Send.Frame.Message, &m_clientID, sizeof(m_clientID));
            memcpy(m_STC_Comm_HDLC_Send.Frame.Message + sizeof(m_clientID), &cmd, sizeof(cmd));
            crc = CalCRC((UINT8*)m_STC_Comm_HDLC_Send.Frame.Message, size_message, CRC_SEED);
            memcpy(&(m_STC_Comm_HDLC_Send.Frame.Crc), &crc, sizeof(crc));
            m_STC_Comm_HDLC_Send.Frame.Stop = HDLC_STOP_BIT;
            ByteStuffing_Frame_MOSI(&m_STC_Comm_HDLC_Send, frame, &index_frame, size_message);

            pWiFiClient->write(reinterpret_cast<char*>(frame), ++index_frame);
            pWiFiClient->flush();
        }
            break;

        case EN_CMD_UI::UI_CMD_FILE_DOWNLOAD:
        {
            uint8_t frame[FRAME_MAXBUFSIZE] = { 0, };
            uint16_t index_frame = 0;
            uint16_t crc = 0;
            size_t size_message = sizeof(uint32_t) + sizeof(uint8_t) + sizeof(m_STC_File_Ack_Send);
            uint8_t cmd = EN_CMD_UI::UI_CMD_FILE_DOWNLOAD;

            memset(m_STC_Comm_HDLC_Send.Frame.Message, 0, sizeof(uint8_t) * FRAME_MAXBUFSIZE);
            m_STC_Comm_HDLC_Send.Frame.Start = HDLC_START_BIT;
            //m_STC_Comm_HDLC_Send.Frame.Message = new uint8_t[size_message];
            //memset(m_STC_Comm_HDLC_Send.Frame.Message, 0, size_message);
            memcpy(m_STC_Comm_HDLC_Send.Frame.Message, &m_clientID, sizeof(m_clientID));
            memcpy(m_STC_Comm_HDLC_Send.Frame.Message + sizeof(m_clientID), &cmd, sizeof(cmd));
            memcpy(m_STC_Comm_HDLC_Send.Frame.Message + sizeof(m_clientID) + sizeof(cmd), &m_STC_File_Ack_Send, sizeof(m_STC_File_Ack_Send));
            crc = CalCRC((UINT8*)m_STC_Comm_HDLC_Send.Frame.Message, size_message, CRC_SEED);
            memcpy(&(m_STC_Comm_HDLC_Send.Frame.Crc), &crc, sizeof(crc));
            m_STC_Comm_HDLC_Send.Frame.Stop = HDLC_STOP_BIT;
            ByteStuffing_Frame_MOSI(&m_STC_Comm_HDLC_Send, frame, &index_frame, size_message);

            pWiFiClient->write(reinterpret_cast<char*>(frame), ++index_frame);
            pWiFiClient->flush();
        }
            break;

        case EN_CMD_UI::UI_CMD_ACK:
            break;

        case EN_CMD_UI::UI_CMD_NACK:
        {
            uint8_t frame[FRAME_MAXBUFSIZE] = { 0, };
            uint16_t index_frame = 0;
            uint16_t crc = 0;
            size_t size_message = sizeof(uint32_t) + sizeof(uint8_t);
            uint8_t cmd = EN_CMD_UI::UI_CMD_NACK;

            memset(m_STC_Comm_HDLC_Send.Frame.Message, 0, sizeof(uint8_t) * FRAME_MAXBUFSIZE);
            m_STC_Comm_HDLC_Send.Frame.Start = HDLC_START_BIT;
            //m_STC_Comm_HDLC_Send.Frame.Message = new uint8_t[size_message];
            //memset(m_STC_Comm_HDLC_Send.Frame.Message, 0, size_message);
            memcpy(m_STC_Comm_HDLC_Send.Frame.Message, &m_clientID, sizeof(m_clientID));
            memcpy(m_STC_Comm_HDLC_Send.Frame.Message + sizeof(m_clientID), &cmd, sizeof(cmd));
            crc = CalCRC((UINT8*)m_STC_Comm_HDLC_Send.Frame.Message, size_message, CRC_SEED);
            memcpy(&(m_STC_Comm_HDLC_Send.Frame.Crc), &crc, sizeof(crc));
            m_STC_Comm_HDLC_Send.Frame.Stop = HDLC_STOP_BIT;
            ByteStuffing_Frame_MOSI(&m_STC_Comm_HDLC_Send, frame, &index_frame, size_message);

            pWiFiClient->write(reinterpret_cast<char*>(frame), ++index_frame);
            pWiFiClient->flush();
        }   
            break;

        default:
            break;
        }

        // if(m_STC_Comm_HDLC_Send.Frame.Message)
        // {
        //     delete[] m_STC_Comm_HDLC_Send.Frame.Message;
        //     m_STC_Comm_HDLC_Send.Frame.Message = nullptr;
        // }

        //xSemaphoreGive(g_busMutex);
    }

    return iRet;
}

int User::SendData_HeartBeat(uint8_t cmd)
{
    WiFiClient* pWiFiClient = g_custom_wifi->getpWiFiClient();

    if(!pWiFiClient) return SOCKET_ERROR;
    if(!pWiFiClient->connected()) return SOCKET_ERROR;
    if(!m_clientID) return SOCKET_ERROR;   
    if(m_State_WiFi != static_cast<uint8_t>(STATE_WIFI::ST_CONNECTED)) return SOCKET_ERROR;  

    int iRet = SOCKET_ERROR;

    switch (cmd)
    {
    case EN_CMD_UI::UI_CMD_STATUS:
    {
        uint8_t frame[FRAME_MAXBUFSIZE] = { 0, };
        uint16_t index_frame = 0;
        uint16_t crc = 0;
        size_t size_message = sizeof(uint32_t) + sizeof(uint8_t) + sizeof(STC_UI) + 30;
        uint8_t cmd = EN_CMD_UI::UI_CMD_STATUS;

        memset(m_STC_Comm_HDLC_HeartBeat.Frame.Message, 0, sizeof(uint8_t) * FRAME_MAXBUFSIZE);
        m_STC_Comm_HDLC_HeartBeat.Frame.Start = HDLC_START_BIT;
        //m_STC_Comm_HDLC_HeartBeat.Frame.Message = new uint8_t[size_message];
        //memset(m_STC_Comm_HDLC_HeartBeat.Frame.Message, 0, size_message);
        memcpy(m_STC_Comm_HDLC_HeartBeat.Frame.Message, &m_clientID, sizeof(m_clientID));
        memcpy(m_STC_Comm_HDLC_HeartBeat.Frame.Message + sizeof(m_clientID), &cmd, sizeof(cmd));
        memcpy(m_STC_Comm_HDLC_HeartBeat.Frame.Message + sizeof(m_clientID) + sizeof(cmd), &m_STC_Ui_Recv, sizeof(STC_UI));
        crc = CalCRC((UINT8*)m_STC_Comm_HDLC_HeartBeat.Frame.Message, size_message, CRC_SEED);
        memcpy(&(m_STC_Comm_HDLC_HeartBeat.Frame.Crc), &crc, sizeof(crc));
        m_STC_Comm_HDLC_HeartBeat.Frame.Stop = HDLC_STOP_BIT;
        ByteStuffing_Frame_MOSI(&m_STC_Comm_HDLC_HeartBeat, frame, &index_frame, size_message);

        if(pWiFiClient->write(reinterpret_cast<char*>(frame), ++index_frame) <=  0){
            Serial.println("Fila to SendData to User");
            pWiFiClient->stop();
        }
        //pWiFiClient->flush();
    }
        break;
    default:
        break;
    }

    // if(m_STC_Comm_HDLC_HeartBeat.Frame.Message)
    // {
    //     delete[] m_STC_Comm_HDLC_HeartBeat.Frame.Message;
    //     m_STC_Comm_HDLC_HeartBeat.Frame.Message = nullptr;
    // }

    return iRet;
}

void User::ProcessCommbuf(uint8_t* TempBuf, uint8_t* ByteStuffingBuf)
{
    uint16_t bufsize = m_queue->GetDataLength();

    // 버퍼에 데이터가 없는 경우
    if(!bufsize) return;

    uint16_t start_bit_count = 0;  
    uint16_t stop_bit_count = 0;
    uint16_t start_bit_index = 0;
    uint16_t stop_bit_index = 0;
    uint16_t index = 0;
    uint16_t index_bytestuffing = 0;
    uint16_t index_message = 0;
    uint16_t index_crc = 0;
    uint16_t framesize = 0;
    uint16_t messagesize = 0;

    // 버퍼 메모리 초기화
    memset(TempBuf, 0, bufsize * sizeof(uint8_t));
    //memset(TempBuf, 0, MAXBUFSIZE * sizeof(uint8_t));

    // 버퍼 메모리에 메모리 복사 및 Start, Stop 비트 조사
    index = m_queue->GetTail();
    for(int i = 0; i < bufsize; i++)
    {
        TempBuf[i] = m_queue->GetData(index++);
        if(TempBuf[i] == HDLC_START_BIT)
        {
            start_bit_count++;
            start_bit_index = i;
            break;
        }

        m_queue->Delete(1);
        index &= (MAXBUFSIZE - 1);
    }

    // start_bit_count < 1 이면 무시
    if(start_bit_count < 1) return;

    for(int i = start_bit_index + 1; i < bufsize; i++)
    {
        TempBuf[i] = m_queue->GetData(index++);
        if(TempBuf[i] == HDLC_STOP_BIT)
        {
            stop_bit_count++;
            stop_bit_index = i;
            break;
        }
        else if(TempBuf[i] == HDLC_START_BIT)
        {
            m_queue->Delete((uint16_t)(i - start_bit_index));
            break;
        }

        index &= (MAXBUFSIZE - 1);
    }

    // stop_bit_count < 1이면 무시
    if(stop_bit_count < 1) return;

    // Data ByteStuffing
    //memset(ByteStuffingBuf, 0, sizeof(ByteStuffingBuf));

    framesize = stop_bit_index - start_bit_index + 1;
    index = start_bit_index + 1;

    ByteStuffingBuf[index_bytestuffing++] = TempBuf[start_bit_index];
    for(int i = 0; i < framesize - 2; i++)
    {
        if(TempBuf[index + i] == 0x7D)
            ByteStuffingBuf[index_bytestuffing++] = (TempBuf[index + (++i)] ^ HDLC_BYTE_STUFFING);
        else
            ByteStuffingBuf[index_bytestuffing++] = TempBuf[index + i];
    }
    ByteStuffingBuf[index_bytestuffing++] = TempBuf[stop_bit_index];

    // Frame 구조체에 메모리 복사
    STC_COMM_HDLC_RECV STC_Comm_HDLC_Recv;

    // Start
    STC_Comm_HDLC_Recv.Frame.Start = ByteStuffingBuf[0];

    // Message
    messagesize = index_bytestuffing - 4 > FRAME_MAXBUFSIZE ? FRAME_MAXBUFSIZE + 1 : index_bytestuffing - 3;
    memset(STC_Comm_HDLC_Recv.Frame.Message, 0, sizeof(uint8_t) * messagesize);
    for(uint16_t i = 1; i < messagesize; i++)
    {
        STC_Comm_HDLC_Recv.Frame.Message[index_message++] = ByteStuffingBuf[i];
    }

    // Crc
    for(uint16_t i = index_bytestuffing - 3; i < index_bytestuffing - 1; i++)
    {
        STC_Comm_HDLC_Recv.Frame.Crc[index_crc++] = ByteStuffingBuf[i];
    }

    // Stop
    STC_Comm_HDLC_Recv.Frame.Stop = ByteStuffingBuf[index_bytestuffing - 1];

    // Crc Check
    uint16_t crc_recv = 0, crc_calc = 0;
    memcpy(&crc_recv, STC_Comm_HDLC_Recv.Frame.Crc, sizeof(crc_recv));
    crc_calc = CalCRC((uint8_t*)STC_Comm_HDLC_Recv.Frame.Message, index_message, CRC_SEED);
    
    if(crc_recv == crc_calc)
    {
        //Serial.println("crc ok PC");
        m_STC_Comm_HDLC_Recv_QueueData[m_idx_QueueData] = STC_Comm_HDLC_Recv;
        xQueueSend(m_eventQueue_ProcessRecvData, &m_idx_QueueData, portMAX_DELAY);
        if(++m_idx_QueueData >= 20) m_idx_QueueData = 0;
    }else{
        Serial.println("crc Error PC");
    }

    m_queue->Delete((uint16_t)framesize);
}

void User::ProcessRecvData()
{
    uint8_t idx = 0;
    if(xQueueReceive(m_eventQueue_ProcessRecvData, &idx, portMAX_DELAY)){
        m_STC_Comm_HDLC_Recv = m_STC_Comm_HDLC_Recv_QueueData[idx];

        // cmd 파싱
        uint8_t cmd = 0;
        memcpy(&cmd, m_STC_Comm_HDLC_Recv.Frame.Message, sizeof(cmd)); 
        switch(cmd)
        {
        case EN_CMD_UI::UI_CMD_SET_CLIENTID:
            memcpy(&m_clientID, m_STC_Comm_HDLC_Recv.Frame.Message + sizeof(cmd), sizeof(m_clientID));
            g_custom_ui->SendCmdToQueue(static_cast<uint16_t>(Custom_UI::CUI_CMD::CUI_CMD_RECV_CLIENTID));
            break;

        case EN_CMD_UI::UI_CMD_VER:
            break;

        case EN_CMD_UI::UI_CMD_STATUS:
            break;  

        case EN_CMD_UI::UI_CMD_FILE_RDY:
            memcpy(&(m_STC_File_Info_Recv), m_STC_Comm_HDLC_Recv.Frame.Message + sizeof(cmd), sizeof(m_STC_File_Info_Recv));
            ProcessData_File_Info();
            break;

        case EN_CMD_UI::UI_CMD_FILE_FINISH:
            ProcessData_Finish();
            break;

        case EN_CMD_UI::UI_CMD_FILE_DOWNLOAD:
            memcpy(&(m_STC_File_Buf_Recv), m_STC_Comm_HDLC_Recv.Frame.Message + sizeof(cmd), sizeof(m_STC_File_Buf_Recv));
            ProcessData_File_Buf();
            break;

        case EN_CMD_UI::UI_CMD_ACK:
            break;

        case EN_CMD_UI::UI_CMD_NACK:
            ProcessData_File_Nack();
            break;

        default:
            break;
        }
    }
}

void User::ProcessData_File_Info()
{
    switch(m_STC_File_Info_Recv.Sel)
    {
    case EN_SEL_FILE::FILE_SEL_MCU:
    {
        g_controller->SetSTC_File_Info_Send(&m_STC_File_Info_Recv);
        g_controller->SetCmd(EN_CMD_UI::UI_CMD_FILE_RDY);
        g_custom_ui->SendCmdToQueue(static_cast<uint16_t>(Custom_UI::CUI_CMD::CUI_CMD_START_LCD_UPDATE));
    }
        break;
    case EN_SEL_FILE::FILE_SEL_06A:
    {
        g_controller->SetSTC_File_Info_Send(&m_STC_File_Info_Recv);
        g_controller->SetCmd(EN_CMD_UI::UI_CMD_FILE_RDY);
        g_custom_ui->SendCmdToQueue(static_cast<uint16_t>(Custom_UI::CUI_CMD::CUI_CMD_START_LCD_UPDATE));
    }
        break;
    case EN_SEL_FILE::FILE_SEL_12A:
    {
        g_controller->SetSTC_File_Info_Send(&m_STC_File_Info_Recv);
        g_controller->SetCmd(EN_CMD_UI::UI_CMD_FILE_RDY);
        g_custom_ui->SendCmdToQueue(static_cast<uint16_t>(Custom_UI::CUI_CMD::CUI_CMD_START_LCD_UPDATE));
    }
        break;
    case EN_SEL_FILE::FILE_SEL_18A:
    {
        g_controller->SetSTC_File_Info_Send(&m_STC_File_Info_Recv);
        g_controller->SetCmd(EN_CMD_UI::UI_CMD_FILE_RDY);
        g_custom_ui->SendCmdToQueue(static_cast<uint16_t>(Custom_UI::CUI_CMD::CUI_CMD_START_LCD_UPDATE));
    }
        break;
    case EN_SEL_FILE::FILE_SEL_LOG:
        break;
    case EN_SEL_FILE::FILE_SEL_LCD:
    {
        m_OTABuf = (uint8_t *)heap_caps_malloc(m_STC_File_Info_Recv.FileSize, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
        if(m_OTABuf)
        {
            m_STC_File_Ack_Send.Add = 0;
            m_UpdateFileSize_Remain = m_STC_File_Info_Recv.FileSize;
            m_UpdateFilePage_Remain = (m_STC_File_Info_Recv.FileSize / FILE_BUF_LEN) +
                                      ((m_STC_File_Info_Recv.FileSize % FILE_BUF_LEN) > 0);
            g_custom_ui->SendCmdToQueue(static_cast<uint16_t>(Custom_UI::CUI_CMD::CUI_CMD_START_LCD_UPDATE));
            m_isUpdating_User = true;
            SetCmd(EN_CMD_UI::UI_CMD_FILE_RDY);
        }
        else
        {
            m_OTABuf = nullptr;
            m_isUpdating_User = false;
            SetCmd(EN_CMD_UI::UI_CMD_NACK);
            g_custom_ui->SendCmdToQueue(static_cast<uint16_t>(Custom_UI::CUI_CMD::CUI_CMD_STOP_LCD_UPDATE));
        }
    }
        break;
    default:
        break;
    }
}

void User::ProcessData_File_Buf()
{
    // Serial.print("From PC : ");
    // Serial.println(m_STC_File_Buf_Recv.Add);
    switch(m_STC_File_Info_Recv.Sel)
    {
    case EN_SEL_FILE::FILE_SEL_MCU:
    {
        g_controller->SetSTC_File_Buf_Send(&m_STC_File_Buf_Recv);
        g_controller->SetCmd(EN_CMD_UI::UI_CMD_FILE_DOWNLOAD);
    }
        break;
    case EN_SEL_FILE::FILE_SEL_06A:
    {
        g_controller->SetSTC_File_Buf_Send(&m_STC_File_Buf_Recv);
        g_controller->SetCmd(EN_CMD_UI::UI_CMD_FILE_DOWNLOAD);
    }
        break;
    case EN_SEL_FILE::FILE_SEL_12A:
    {
        g_controller->SetSTC_File_Buf_Send(&m_STC_File_Buf_Recv);
        g_controller->SetCmd(EN_CMD_UI::UI_CMD_FILE_DOWNLOAD);
    }
        break;
    case EN_SEL_FILE::FILE_SEL_18A:
    {
        g_controller->SetSTC_File_Buf_Send(&m_STC_File_Buf_Recv);
        g_controller->SetCmd(EN_CMD_UI::UI_CMD_FILE_DOWNLOAD);
    }
        break;
    case EN_SEL_FILE::FILE_SEL_LOG:
        break;
    case EN_SEL_FILE::FILE_SEL_LCD:
    {
        size_t filesize = m_UpdateFileSize_Remain < FILE_BUF_LEN ? m_UpdateFileSize_Remain : FILE_BUF_LEN;
        memcpy(m_OTABuf + (m_STC_File_Buf_Recv.Add * FILE_BUF_LEN), m_STC_File_Buf_Recv.Buf, filesize);
        m_STC_File_Ack_Send.Add = m_STC_File_Buf_Recv.Add;
        m_UpdateFileSize_Remain -= filesize;
        SetCmd(EN_CMD_UI::UI_CMD_FILE_DOWNLOAD);
    }
        break;
    default:
        break;
    }
}

void User::ProcessData_File_Nack()
{
    switch(m_STC_File_Info_Recv.Sel)
    {      
    case EN_SEL_FILE::FILE_SEL_MCU:
    {
        g_controller->SetCmd(EN_CMD_UI::UI_CMD_NACK);
        g_custom_ui->SendCmdToQueue(static_cast<uint16_t>(Custom_UI::CUI_CMD::CUI_CMD_STOP_LCD_UPDATE));
    }
        break;
    case EN_SEL_FILE::FILE_SEL_06A:
    {
        g_controller->SetCmd(EN_CMD_UI::UI_CMD_NACK);
        g_custom_ui->SendCmdToQueue(static_cast<uint16_t>(Custom_UI::CUI_CMD::CUI_CMD_STOP_LCD_UPDATE));
    }
        break;
    case EN_SEL_FILE::FILE_SEL_12A:
    {
        g_controller->SetCmd(EN_CMD_UI::UI_CMD_NACK);
        g_custom_ui->SendCmdToQueue(static_cast<uint16_t>(Custom_UI::CUI_CMD::CUI_CMD_STOP_LCD_UPDATE));
    }
        break;
    case EN_SEL_FILE::FILE_SEL_18A:
    {
        g_controller->SetCmd(EN_CMD_UI::UI_CMD_NACK);
        g_custom_ui->SendCmdToQueue(static_cast<uint16_t>(Custom_UI::CUI_CMD::CUI_CMD_STOP_LCD_UPDATE));
    }
        break;
    case EN_SEL_FILE::FILE_SEL_LOG:
        break;
    case EN_SEL_FILE::FILE_SEL_LCD:
    {
        //Update.abort();
        if(m_OTABuf){
            heap_caps_free(m_OTABuf);
            m_OTABuf = nullptr;
        }
        m_isUpdating_User = false;
        SetCmd(EN_CMD_UI::UI_CMD_NACK);
        g_custom_ui->SendCmdToQueue(static_cast<uint16_t>(Custom_UI::CUI_CMD::CUI_CMD_STOP_LCD_UPDATE));
    }
        break;
    default:
        break;
    }

    memset(&m_STC_File_Info_Recv, 0, sizeof(m_STC_File_Info_Recv));
    memset(&m_STC_File_Buf_Recv, 0, sizeof(m_STC_File_Buf_Recv));
    memset(&m_STC_File_Ack_Send, 0, sizeof(m_STC_File_Ack_Send));
}

void User::ProcessData_Finish()
{
    switch(m_STC_File_Info_Recv.Sel)
    {
    case EN_SEL_FILE::FILE_SEL_MCU:
    {
        memset(&m_STC_File_Info_Recv, 0, sizeof(m_STC_File_Info_Recv));
        memset(&m_STC_File_Buf_Recv, 0, sizeof(m_STC_File_Buf_Recv));
        memset(&m_STC_File_Ack_Send, 0, sizeof(m_STC_File_Ack_Send));
        g_controller->SetCmd(EN_CMD_UI::UI_CMD_FILE_FINISH);
        g_custom_ui->SendCmdToQueue(static_cast<uint16_t>(Custom_UI::CUI_CMD::CUI_CMD_STOP_LCD_UPDATE));
    }
        break;
    case EN_SEL_FILE::FILE_SEL_06A:
    {
        memset(&m_STC_File_Info_Recv, 0, sizeof(m_STC_File_Info_Recv));
        memset(&m_STC_File_Buf_Recv, 0, sizeof(m_STC_File_Buf_Recv));
        memset(&m_STC_File_Ack_Send, 0, sizeof(m_STC_File_Ack_Send));
        g_controller->SetCmd(EN_CMD_UI::UI_CMD_FILE_FINISH);
        g_custom_ui->SendCmdToQueue(static_cast<uint16_t>(Custom_UI::CUI_CMD::CUI_CMD_STOP_LCD_UPDATE));
    }
        break;
    case EN_SEL_FILE::FILE_SEL_12A:
    {
        memset(&m_STC_File_Info_Recv, 0, sizeof(m_STC_File_Info_Recv));
        memset(&m_STC_File_Buf_Recv, 0, sizeof(m_STC_File_Buf_Recv));
        memset(&m_STC_File_Ack_Send, 0, sizeof(m_STC_File_Ack_Send));
        g_controller->SetCmd(EN_CMD_UI::UI_CMD_FILE_FINISH);
        g_custom_ui->SendCmdToQueue(static_cast<uint16_t>(Custom_UI::CUI_CMD::CUI_CMD_STOP_LCD_UPDATE));
    }
        break;
    case EN_SEL_FILE::FILE_SEL_18A:
    {
        memset(&m_STC_File_Info_Recv, 0, sizeof(m_STC_File_Info_Recv));
        memset(&m_STC_File_Buf_Recv, 0, sizeof(m_STC_File_Buf_Recv));
        memset(&m_STC_File_Ack_Send, 0, sizeof(m_STC_File_Ack_Send));
        g_controller->SetCmd(EN_CMD_UI::UI_CMD_FILE_FINISH);
        g_custom_ui->SendCmdToQueue(static_cast<uint16_t>(Custom_UI::CUI_CMD::CUI_CMD_STOP_LCD_UPDATE));
    }
        break;
    case EN_SEL_FILE::FILE_SEL_LOG:
        break;
    case EN_SEL_FILE::FILE_SEL_LCD:
    {
        if(Update.begin(m_STC_File_Info_Recv.FileSize)){
            //ledcWrite(0, 0);
            gfx.setBrightness(0);
            vTaskDelay(10);
            if(Update.write(m_OTABuf, m_STC_File_Info_Recv.FileSize) == m_STC_File_Info_Recv.FileSize){
                if(Update.end(true)){
                    SetCmd(EN_CMD_UI::UI_CMD_FILE_FINISH);
                    Serial.println("OTA success, rebooting...");
                    heap_caps_free(m_OTABuf);
                    m_OTABuf = nullptr;
                    vTaskDelay(500);
                    ESP.restart();
                }else{
                    Update.abort();
                    //ledcWrite(0, 60);
                    gfx.setBrightness(60);
                    vTaskDelay(10);
                    memset(&m_STC_File_Info_Recv, 0, sizeof(m_STC_File_Info_Recv));
                    memset(&m_STC_File_Buf_Recv, 0, sizeof(m_STC_File_Buf_Recv));
                    memset(&m_STC_File_Ack_Send, 0, sizeof(m_STC_File_Ack_Send));
                    SetCmd(EN_CMD_UI::UI_CMD_NACK);
                    m_isUpdating_User = false;
                    heap_caps_free(m_OTABuf);
                    m_OTABuf = nullptr;
                    g_custom_ui->SendCmdToQueue(static_cast<uint16_t>(Custom_UI::CUI_CMD::CUI_CMD_STOP_LCD_UPDATE));
                }
            }else{
                Update.abort();
                //ledcWrite(0, 60);
                gfx.setBrightness(60);
                vTaskDelay(10);
                memset(&m_STC_File_Info_Recv, 0, sizeof(m_STC_File_Info_Recv));
                memset(&m_STC_File_Buf_Recv, 0, sizeof(m_STC_File_Buf_Recv));
                memset(&m_STC_File_Ack_Send, 0, sizeof(m_STC_File_Ack_Send));
                SetCmd(EN_CMD_UI::UI_CMD_NACK);
                m_isUpdating_User = false;
                heap_caps_free(m_OTABuf);
                m_OTABuf = nullptr;
                g_custom_ui->SendCmdToQueue(static_cast<uint16_t>(Custom_UI::CUI_CMD::CUI_CMD_STOP_LCD_UPDATE));
            }
        }else{
            Update.abort();
            //ledcWrite(0, 60);
            gfx.setBrightness(60);
            vTaskDelay(10);
            memset(&m_STC_File_Info_Recv, 0, sizeof(m_STC_File_Info_Recv));
            memset(&m_STC_File_Buf_Recv, 0, sizeof(m_STC_File_Buf_Recv));
            memset(&m_STC_File_Ack_Send, 0, sizeof(m_STC_File_Ack_Send));
            SetCmd(EN_CMD_UI::UI_CMD_NACK);
            m_isUpdating_User = false;
            heap_caps_free(m_OTABuf);
            m_OTABuf = nullptr;
            g_custom_ui->SendCmdToQueue(static_cast<uint16_t>(Custom_UI::CUI_CMD::CUI_CMD_STOP_LCD_UPDATE));
        }
    }
        break;
    default:
        break;
    }
}

void User::ByteStuffing_Frame_MOSI(STC_COMM_HDLC_SEND* SendData, uint8_t* frame, uint16_t* index_frame, uint16_t size)
{
    // Start
    frame[(*index_frame)++] = SendData->Frame.Start;

    // Message
    for(uint16_t i = 0; i < size; i++)
    {
        if(SendData->Frame.Message[i] == 0x7E || SendData->Frame.Message[i] == 0x7D || SendData->Frame.Message[i] == 0x7F)
        {
            frame[(*index_frame)++] = 0x7D;
            frame[(*index_frame)++] = (SendData->Frame.Message[i] ^ HDLC_BYTE_STUFFING);
        }
        else frame[(*index_frame)++] = SendData->Frame.Message[i];
    }

    // Crc
    for(uint16_t i = 0; i < sizeof(SendData->Frame.Crc); i++)
    {
        if((uint8_t)SendData->Frame.Crc[i] == 0x7E || (uint8_t)SendData->Frame.Crc[i] == 0x7D || (uint8_t)SendData->Frame.Crc[i] == 0x7F)
        {
            frame[(*index_frame)++] = 0x7D;
            frame[(*index_frame)++] = ((uint8_t)SendData->Frame.Crc[i] ^ HDLC_BYTE_STUFFING);
        }
        else frame[(*index_frame)++] = (uint8_t)SendData->Frame.Crc[i];
    }

    // Stop
    frame[(*index_frame)] = SendData->Frame.Stop;
}

uint16_t User::CalCRC(uint8_t *cBuf, uint16_t nLen, uint16_t nSeed)
{
    UINT16 i, nRet = nSeed;

    for (i=0; i<nLen; i++)
        nRet = (nRet << 8) ^ CRC_TABLE[((nRet >>8) & 0xff) ^ cBuf[i]];

    return nRet;
}


Queue* User::GetQueue()
{
    return m_queue;
}

uint32_t User::GetclientID()
{
    return m_clientID;
}

bool User::GetisUpdating_User()
{
    return m_isUpdating_User;
}

void User::SetSTC_Ui_Recv(STC_UI *buf)
{
    memcpy(&m_STC_Ui_Recv, buf, sizeof(m_STC_Ui_Recv));
}

void User::SetSTC_File_Info_Recv(STC_FILE_INFO *buf)
{
    memcpy(&m_STC_File_Info_Recv, buf, sizeof(STC_FILE_INFO));
}

void User::SetSTC_File_Buf_Recv(STC_FILE_BUF *buf)
{
    memcpy(&m_STC_File_Buf_Recv, buf, sizeof(STC_FILE_BUF));
}

void User::SetSTC_File_Ack_Send(STC_FILE_ACK *buf)
{
    memcpy(&m_STC_File_Ack_Send, buf, sizeof(STC_FILE_ACK));
}

void User::SetUpdateFilePage_Remain(size_t page)
{
    m_UpdateFilePage_Remain = page;
}