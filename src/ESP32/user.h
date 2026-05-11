#ifndef _USER
#define _USER

#include <freertos/FreeRTOS.h>
#include <freertos/queue.h>
#include "comm_protocol.h"
#include "define_public.h"

class Queue;
class HardwareSerial;
class User
{
public:
    User();
    ~User();

private: // member
    Queue* m_queue;
    HardwareSerial* m_serial;
    uint32_t m_clientID;
    uint8_t m_State_WiFi;

    // comm_protocol
    STC_COMM_HDLC_SEND m_STC_Comm_HDLC_HeartBeat;
    STC_COMM_HDLC_RECV m_STC_Comm_HDLC_Recv;
    STC_COMM_HDLC_SEND m_STC_Comm_HDLC_Send;
    STC_UI m_STC_Ui_Recv;

    // system version update
    uint8_t* m_OTABuf;
    STC_FILE_INFO m_STC_File_Info_Recv;
    STC_FILE_BUF m_STC_File_Buf_Recv;
    STC_FILE_ACK m_STC_File_Ack_Send;
    size_t m_UpdateFileSize_Remain;
    size_t m_UpdateFilePage_Remain;
    bool m_isUpdating_User;

    // event queue
    uint8_t m_idx_QueueData;
    STC_COMM_HDLC_RECV *m_STC_Comm_HDLC_Recv_QueueData;
    QueueHandle_t m_eventQueue_ProcessRecvData;
    QueueHandle_t m_eventQueue_ProcessCmd;

    // timeout
    uint16_t m_CntTimeout_HeartBeat;

public: // methods
    void Init();
    void SetCmd(uint8_t cmd);
    void ProcessCmd();
    void RecvData();
    int SendData(uint8_t cmd);
    int SendData_HeartBeat(uint8_t cmd);
    void ProcessCommbuf(uint8_t* TempBuf, uint8_t* ByteStuffingBuf);
    void ProcessRecvData();
    void ProcessData_File_Info();
    void ProcessData_File_Buf();
    void ProcessData_File_Nack();
    void ProcessData_Finish();

    void ByteStuffing_Frame_MOSI(STC_COMM_HDLC_SEND* SendData, uint8_t* frame, uint16_t* index_frame, uint16_t size);
    uint16_t CalCRC(uint8_t *cBuf, uint16_t nLen, uint16_t nSeed);

    // getter, setter
    Queue* GetQueue();
    uint32_t GetclientID();
    bool GetisUpdating_User();
    void SetSTC_Ui_Recv(STC_UI *buf);
    void SetSTC_File_Info_Recv(STC_FILE_INFO *buf);
    void SetSTC_File_Buf_Recv(STC_FILE_BUF *buf);
    void SetSTC_File_Ack_Send(STC_FILE_ACK *buf);
    void SetUpdateFilePage_Remain(size_t page);
};

extern User *g_user;
#endif