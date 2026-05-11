#ifndef _CONTROLLER
#define _CONTROLLER

#include <freertos/FreeRTOS.h>
#include <freertos/queue.h>
#include "comm_protocol.h"

class Queue;
class HardwareSerial;
class Controller
{
public:
    Controller();
    ~Controller();

public: // UI 관련 event
    // Main
    void onClickedButtonMoveToScreenManual();
    void onClickedButtonMoveToScreenAuto();
    void onLongPressedButtonMoveToScreenAuto();
    void onClickedButtonMoveToScreenProg();
    void onLongPressedButtonMoveToScreenProg();
    void onClickedButtonMoveToScreenBat();
    void onLongPressedButtonMoveToScreenBat();
    void onClickedLabelBatterySelectTarget06AMain();
    void onClickedLabelBatterySelectTarget12AMain();
    void onClickedLabelBatterySelectTarget18AMain();
    void onValueChangedDropdownVolMain(uint8_t idx);

    // Manual
    void onClickedButtonMoveToSceenMainManual();
    void onClickedButtonACCOFFManual();
    void onClickedButtonACCONManual();
    void onClickedButtonVCCOFFManual();
    void onClickedButtonVCCONManual();
    void onClickedButtonSwitchOFFManual();
    void onClickedButtonSwitchLOWManual();
    void onClickedButtonSwitchHIGHManual();
    void onClickedButtonLoadOFFManual();
    void onClickedButtonLoadOUTManual();
    void onClickedButtonLoadBatManual();
    void onClickedButtonLoadBothManual();

    // Auto
    void onClickedButtonMoveToSceenMainAuto();
    void onClickedButtonSendCommandAuto(UNI_AUTO_UI val);

    // Prog
    void onClickedButtonSendCommandProg();
    void onClickedButtonMoveToSceenMainProg();
    void onClickedButtonMoodSaveProg();
    void onClickedButtonMoodONProg();
    void onClickedButtonMoodOFFProg();
    void onClickedButtonShareOFFProg();
    void onClickedButtonShare12D5VProg();
    void onClickedButtonShare12D3VProg();
    void onClickedButtonUnitWATTProg();
    void onClickedButtonUnitAMPProg();

    // Bat
    void onClickedButtonMoveToSceenMainBat();
    void onClickedButtonSendCommandBat(UNI_BAT_UI val);

private: // member
    Queue* m_queue;
    Queue* m_queue_Log;
    HardwareSerial* m_serial;

    // protocol data
    STC_COMM_HDLC_RECV m_STC_Comm_HDLC_Recv;
    STC_COMM_HDLC_SEND m_STC_Comm_HDLC_Send;

    // system version update
    STC_FILE_INFO m_STC_File_Info_Send;
    STC_FILE_BUF m_STC_File_Buf_Send;
    STC_FILE_ACK m_STC_File_Ack_Recv;
    size_t m_UpdateFilePage_Remain;

    // log data download

    // recv data
    STC_VER_INFO m_STC_Ver_Info_Recv;
    STC_UI m_STC_Ui_Recv;
    STC_FILE_INFO m_Uploaded_Files_Info_Recv[EN_SEL_FILE::FILE_SEL_LEN];   // 06A, 12A, 18A

    // send data
    STC_UI m_STC_Ui_Send;

    // event queue
    uint8_t m_idx_QueueData;
    STC_COMM_HDLC_RECV *m_STC_Comm_HDLC_Recv_QueueData;
    QueueHandle_t m_eventQueue_ProcessRecvData;
    QueueHandle_t m_eventQueue_ProcessCmd_File;
    QueueHandle_t m_eventQueue_ProcessCmd_Ctrl;

    // timeout
    bool m_isConnected_Controller;
    uint16_t m_CntTimeout_HeartBeat;
    
public: // methods
    void Init();
    void SetCmd(uint8_t cmd);
    void RecvData();
    int SendData_File(uint8_t cmd);
    int SendData_Ctrl(uint8_t *buf, uint16_t len);
    void ProcessCommbuf(uint8_t* TempBuf, uint8_t* ByteStuffingBuf);
    void ProcessRecvData();
    void ProcessCmd_File();
    void ProcessCmd_Ctrl();
    void ProcessData_File_Info();
    void ProcessData_File_Buf();
    void ProcessData_File_Nack();
    void ProcessData_Finish();
    void MonitoringHeartBeat();

    void ByteStuffing_Frame_MOSI(STC_COMM_HDLC_SEND* SendData, uint8_t* frame, uint16_t* index_frame, uint16_t size);
    uint16_t CalCRC(uint8_t *cBuf, uint16_t nLen, uint16_t nSeed);

    // getter, setter
    Queue* GetQueue();
    Queue* GetQueueLog();
    const STC_VER_INFO GetSTC_Ver_Info_Recv();
    const STC_UI GetSTC_Ui_Recv();
    const STC_FILE_INFO GetUploaded_Files_Info_Recv(EN_SEL_FILE sel);
    const bool GetisConnected_Controller();
    void SetSTC_File_Info_Send(STC_FILE_INFO *buf);
    void SetSTC_File_Buf_Send(STC_FILE_BUF *buf);
    void SetSTC_File_Ack_Recv(STC_FILE_ACK *buf);
    void SetUpdateFilePage_Remain(size_t page);
};

extern Controller *g_controller;
#endif