#include "controller.h"
#include "user.h"
#include "custom_ui.h"
#include "custom_wifi.h"
#include "queue.h"

// Library
#include <stdlib.h>
#include <string.h>
#include <malloc.h>
#include <Hardwareserial.h>

#define SOCKET_ERROR -1

Controller::Controller()
    : m_queue(nullptr),
      m_queue_Log(nullptr),
      m_serial(&Serial1),
      m_idx_QueueData(0),
      m_STC_Comm_HDLC_Recv_QueueData(nullptr),
      m_isConnected_Controller(false),
      m_CntTimeout_HeartBeat(TIMEOUT_HEARTBEAT)
{
    Init();
}

Controller::~Controller()
{
    if(m_queue) heap_caps_free(m_queue);
    if(m_queue_Log) heap_caps_free(m_queue_Log);
    if(m_STC_Comm_HDLC_Recv_QueueData) heap_caps_free(m_STC_Comm_HDLC_Recv_QueueData);
}

// UI 관련 event
// Main
void Controller::onClickedButtonMoveToScreenManual()
{
    memcpy(&m_STC_Ui_Send.Ctrl.Flag, &m_STC_Ui_Recv.Ctrl.Flag, sizeof(UNI_CTRL_UI));
    m_STC_Ui_Send.Ctrl.Flag.Bits.Mode = EN_FIX_RUN_MODE::RUN_SEL_MANUAL;
    SetCmd(EN_CMD_UI::UI_CMD_CTRL);
    SetCmd(EN_CMD_UI::UI_CMD_LCD_PAGE);
}

void Controller::onClickedButtonMoveToScreenAuto()
{
    memcpy(&m_STC_Ui_Send.Ctrl.Flag, &m_STC_Ui_Recv.Ctrl.Flag, sizeof(UNI_CTRL_UI));
    m_STC_Ui_Send.Ctrl.Flag.Bits.Mode = EN_FIX_RUN_MODE::RUN_SEL_AUTO;
    SetCmd(EN_CMD_UI::UI_CMD_CTRL);
}

void Controller::onLongPressedButtonMoveToScreenAuto()
{
    SetCmd(EN_CMD_UI::UI_CMD_LCD_PAGE);
}

void Controller::onClickedButtonMoveToScreenProg()
{
    memcpy(&m_STC_Ui_Send.Ctrl.Flag, &m_STC_Ui_Recv.Ctrl.Flag, sizeof(UNI_CTRL_UI));
    m_STC_Ui_Send.Ctrl.Flag.Bits.Mode = EN_FIX_RUN_MODE::RUN_SEL_PROG;
    SetCmd(EN_CMD_UI::UI_CMD_CTRL);
}

void Controller::onLongPressedButtonMoveToScreenProg()
{
    SetCmd(EN_CMD_UI::UI_CMD_LCD_PAGE);
}

void Controller::onClickedButtonMoveToScreenBat()
{
    memcpy(&m_STC_Ui_Send.Ctrl.Flag, &m_STC_Ui_Recv.Ctrl.Flag, sizeof(UNI_CTRL_UI));
    m_STC_Ui_Send.Ctrl.Flag.Bits.Mode = EN_FIX_RUN_MODE::RUN_SEL_BAT;
    SetCmd(EN_CMD_UI::UI_CMD_CTRL);
}

void Controller::onLongPressedButtonMoveToScreenBat()
{
    SetCmd(EN_CMD_UI::UI_CMD_LCD_PAGE);
}

void Controller::onClickedLabelBatterySelectTarget06AMain()
{
    memcpy(&m_STC_Ui_Send.Ctrl.Flag, &m_STC_Ui_Recv.Ctrl.Flag, sizeof(UNI_CTRL_UI));
    m_STC_Ui_Send.Ctrl.Flag.Bits.Sel = EN_SEL_FILE::FILE_SEL_06A;
    SetCmd(EN_CMD_UI::UI_CMD_CTRL);
}

void Controller::onClickedLabelBatterySelectTarget12AMain()
{
    memcpy(&m_STC_Ui_Send.Ctrl.Flag, &m_STC_Ui_Recv.Ctrl.Flag, sizeof(UNI_CTRL_UI));
    m_STC_Ui_Send.Ctrl.Flag.Bits.Sel = EN_SEL_FILE::FILE_SEL_12A;
    SetCmd(EN_CMD_UI::UI_CMD_CTRL);
}

void Controller::onClickedLabelBatterySelectTarget18AMain()
{
    memcpy(&m_STC_Ui_Send.Ctrl.Flag, &m_STC_Ui_Recv.Ctrl.Flag, sizeof(UNI_CTRL_UI));
    m_STC_Ui_Send.Ctrl.Flag.Bits.Sel = EN_SEL_FILE::FILE_SEL_18A;
    SetCmd(EN_CMD_UI::UI_CMD_CTRL);
}

void Controller::onValueChangedDropdownVolMain(uint8_t idx)
{
    memcpy(&m_STC_Ui_Send.Ctrl.Flag, &m_STC_Ui_Recv.Ctrl.Flag, sizeof(UNI_CTRL_UI));
    m_STC_Ui_Send.Ctrl.Flag.Bits.Vol = idx;
    SetCmd(EN_CMD_UI::UI_CMD_CTRL);
}

// Manual
void Controller::onClickedButtonMoveToSceenMainManual()
{
    SetCmd(EN_CMD_UI::UI_CMD_LCD_PAGE);
}

void Controller::onClickedButtonACCOFFManual()
{
    memcpy(&m_STC_Ui_Send.Ctrl.Manual, &m_STC_Ui_Recv.Ctrl.Manual, sizeof(UNI_MANUAL_UI));
    m_STC_Ui_Send.Ctrl.Manual.Bits.ACC = 0;
    SetCmd(EN_CMD_UI::UI_CMD_CTRL_MANUAL);
}

void Controller::onClickedButtonACCONManual()
{
    memcpy(&m_STC_Ui_Send.Ctrl.Manual, &m_STC_Ui_Recv.Ctrl.Manual, sizeof(UNI_MANUAL_UI));
    m_STC_Ui_Send.Ctrl.Manual.Bits.ACC = 1;
    SetCmd(EN_CMD_UI::UI_CMD_CTRL_MANUAL);
}

void Controller::onClickedButtonVCCOFFManual()
{
    memcpy(&m_STC_Ui_Send.Ctrl.Manual, &m_STC_Ui_Recv.Ctrl.Manual, sizeof(UNI_MANUAL_UI));
    m_STC_Ui_Send.Ctrl.Manual.Bits.VCC = 0;
    SetCmd(EN_CMD_UI::UI_CMD_CTRL_MANUAL);
}

void Controller::onClickedButtonVCCONManual()
{
    memcpy(&m_STC_Ui_Send.Ctrl.Manual, &m_STC_Ui_Recv.Ctrl.Manual, sizeof(UNI_MANUAL_UI));
    m_STC_Ui_Send.Ctrl.Manual.Bits.VCC = 1;
    SetCmd(EN_CMD_UI::UI_CMD_CTRL_MANUAL);
}

void Controller::onClickedButtonSwitchOFFManual()
{
    memcpy(&m_STC_Ui_Send.Ctrl.Manual, &m_STC_Ui_Recv.Ctrl.Manual, sizeof(UNI_MANUAL_UI));
    m_STC_Ui_Send.Ctrl.Manual.Bits.SW = 0;
    SetCmd(EN_CMD_UI::UI_CMD_CTRL_MANUAL);
}

void Controller::onClickedButtonSwitchLOWManual()
{
    memcpy(&m_STC_Ui_Send.Ctrl.Manual, &m_STC_Ui_Recv.Ctrl.Manual, sizeof(UNI_MANUAL_UI));
    m_STC_Ui_Send.Ctrl.Manual.Bits.SW = 1;
    SetCmd(EN_CMD_UI::UI_CMD_CTRL_MANUAL);
}

void Controller::onClickedButtonSwitchHIGHManual()
{
    memcpy(&m_STC_Ui_Send.Ctrl.Manual, &m_STC_Ui_Recv.Ctrl.Manual, sizeof(UNI_MANUAL_UI));
    m_STC_Ui_Send.Ctrl.Manual.Bits.SW = 2;
    SetCmd(EN_CMD_UI::UI_CMD_CTRL_MANUAL);
}

void Controller::onClickedButtonLoadOFFManual()
{
    memcpy(&m_STC_Ui_Send.Ctrl.Manual, &m_STC_Ui_Recv.Ctrl.Manual, sizeof(UNI_MANUAL_UI));
    m_STC_Ui_Send.Ctrl.Manual.Bits.Load = 0;
    SetCmd(EN_CMD_UI::UI_CMD_CTRL_MANUAL);
}

void Controller::onClickedButtonLoadOUTManual()
{
    memcpy(&m_STC_Ui_Send.Ctrl.Manual, &m_STC_Ui_Recv.Ctrl.Manual, sizeof(UNI_MANUAL_UI));
    m_STC_Ui_Send.Ctrl.Manual.Bits.Load = 1;
    SetCmd(EN_CMD_UI::UI_CMD_CTRL_MANUAL);
}

void Controller::onClickedButtonLoadBatManual()
{
    memcpy(&m_STC_Ui_Send.Ctrl.Manual, &m_STC_Ui_Recv.Ctrl.Manual, sizeof(UNI_MANUAL_UI));
    m_STC_Ui_Send.Ctrl.Manual.Bits.Load = 2;
    SetCmd(EN_CMD_UI::UI_CMD_CTRL_MANUAL);
}

void Controller::onClickedButtonLoadBothManual()
{
    memcpy(&m_STC_Ui_Send.Ctrl.Manual, &m_STC_Ui_Recv.Ctrl.Manual, sizeof(UNI_MANUAL_UI));
    m_STC_Ui_Send.Ctrl.Manual.Bits.Load = 3;
    SetCmd(EN_CMD_UI::UI_CMD_CTRL_MANUAL);
}


// Auto
void Controller::onClickedButtonMoveToSceenMainAuto()
{
    SetCmd(EN_CMD_UI::UI_CMD_LCD_PAGE);
}

void Controller::onClickedButtonSendCommandAuto(UNI_AUTO_UI val)
{
    memcpy(&m_STC_Ui_Send.Ctrl.Auto, &m_STC_Ui_Recv.Ctrl.Auto, sizeof(UNI_AUTO_UI));
    m_STC_Ui_Send.Ctrl.Auto = val;
    SetCmd(EN_CMD_UI::UI_CMD_CTRL_AUTO);
}

// Prog
void Controller::onClickedButtonSendCommandProg()
{
    SetCmd(EN_CMD_UI::UI_CMD_CTRL_PROG);
}

void Controller::onClickedButtonMoveToSceenMainProg()
{
    SetCmd(EN_CMD_UI::UI_CMD_LCD_PAGE);
}

void Controller::onClickedButtonMoodSaveProg()
{
    m_STC_Ui_Send.Ctrl.Prog.Bits.Mood = 0;
}

void Controller::onClickedButtonMoodONProg()
{
    m_STC_Ui_Send.Ctrl.Prog.Bits.Mood = 1;
}

void Controller::onClickedButtonMoodOFFProg()
{
    m_STC_Ui_Send.Ctrl.Prog.Bits.Mood = 2;
}

void Controller::onClickedButtonShareOFFProg()
{
    m_STC_Ui_Send.Ctrl.Prog.Bits.Share = 0;
}

void Controller::onClickedButtonShare12D5VProg()
{
    m_STC_Ui_Send.Ctrl.Prog.Bits.Share = 1;
}

void Controller::onClickedButtonShare12D3VProg()
{
    m_STC_Ui_Send.Ctrl.Prog.Bits.Share = 2;
}

void Controller::onClickedButtonUnitWATTProg()
{
    m_STC_Ui_Send.Ctrl.Prog.Bits.Unit = 1;
}

void Controller::onClickedButtonUnitAMPProg()
{
    m_STC_Ui_Send.Ctrl.Prog.Bits.Unit = 0;
}

// Bat
void Controller::onClickedButtonMoveToSceenMainBat()
{
    SetCmd(EN_CMD_UI::UI_CMD_LCD_PAGE);
}

void Controller::onClickedButtonSendCommandBat(UNI_BAT_UI val)
{
    memcpy(&m_STC_Ui_Send.Ctrl.Bat, &m_STC_Ui_Recv.Ctrl.Bat, sizeof(UNI_BAT_UI));
    m_STC_Ui_Send.Ctrl.Bat = val;
    SetCmd(EN_CMD_UI::UI_CMD_CTRL_BAT);
}

void Controller::Init()
{
    void *mem = nullptr;
    mem = heap_caps_malloc(sizeof(Queue), MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
    m_queue = new(mem) Queue();
    mem = (Queue *)heap_caps_malloc(sizeof(Queue), MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
    m_queue_Log = new(mem) Queue();
    m_STC_Comm_HDLC_Recv_QueueData = (STC_COMM_HDLC_RECV *)heap_caps_malloc(sizeof(STC_COMM_HDLC_RECV) * 20, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
    m_eventQueue_ProcessRecvData = xQueueCreate(20, sizeof(uint8_t));
    m_eventQueue_ProcessCmd_File = xQueueCreate(20, sizeof(uint8_t));
    m_eventQueue_ProcessCmd_Ctrl = xQueueCreate(20, sizeof(uint16_t) + sizeof(STC_UI));

    memset(&m_STC_Comm_HDLC_Recv, 0, sizeof(m_STC_Comm_HDLC_Recv));
    memset(&m_STC_Comm_HDLC_Send, 0, sizeof(m_STC_Comm_HDLC_Send));
    memset(&m_STC_File_Info_Send, 0, sizeof(m_STC_File_Info_Send));
    memset(&m_STC_File_Buf_Send, 0, sizeof(m_STC_File_Buf_Send));
    memset(&m_STC_File_Ack_Recv, 0, sizeof(m_STC_File_Ack_Recv));
    m_UpdateFilePage_Remain = 0;

    memset(&m_STC_Ui_Recv, 0, sizeof(m_STC_Ui_Recv));
    memset(m_Uploaded_Files_Info_Recv, 0, sizeof(m_Uploaded_Files_Info_Recv));
    memset(&m_STC_Ui_Send, 0, sizeof(m_STC_Ui_Send));
 
}

void Controller::SetCmd(uint8_t cmd)
{
    switch(cmd){
    case EN_CMD_UI::UI_CMD_RESET:
        break;
    case EN_CMD_UI::UI_CMD_VER:{
        uint8_t buf[0x10] = {0};
        uint16_t len = sizeof(cmd);
        memcpy(buf, &len, sizeof(len));
        memcpy(buf + sizeof(len), &cmd, sizeof(cmd));
        xQueueSend(m_eventQueue_ProcessCmd_Ctrl, buf, portMAX_DELAY);
    }   break;
    case EN_CMD_UI::UI_CMD_CTRL:{
        uint8_t buf[0x10] = {0};
        uint16_t len = sizeof(cmd) + sizeof(m_STC_Ui_Send.Ctrl.Flag);
        memcpy(buf, &len, sizeof(len));
        memcpy(buf + sizeof(len), &cmd, sizeof(cmd));
        memcpy(buf + sizeof(len) + sizeof(cmd), &m_STC_Ui_Send.Ctrl.Flag, sizeof(m_STC_Ui_Send.Ctrl.Flag));
        xQueueSend(m_eventQueue_ProcessCmd_Ctrl, buf, portMAX_DELAY);
    }   break;
    case EN_CMD_UI::UI_CMD_CTRL_MANUAL:{
        uint8_t buf[0x10] = {0};
        uint16_t len = sizeof(cmd) + sizeof(m_STC_Ui_Send.Ctrl.Manual);
        memcpy(buf, &len, sizeof(len));
        memcpy(buf + sizeof(len), &cmd, sizeof(cmd));
        memcpy(buf + sizeof(len) + sizeof(cmd), &m_STC_Ui_Send.Ctrl.Manual, sizeof(m_STC_Ui_Send.Ctrl.Manual));
        xQueueSend(m_eventQueue_ProcessCmd_Ctrl, buf, portMAX_DELAY);
    }   break;
    case EN_CMD_UI::UI_CMD_CTRL_AUTO:{
        uint8_t buf[0x10] = {0};
        uint16_t len = sizeof(cmd) + sizeof(m_STC_Ui_Send.Ctrl.Auto);
        memcpy(buf, &len, sizeof(len));
        memcpy(buf + sizeof(len), &cmd, sizeof(cmd));
        memcpy(buf + sizeof(len) + sizeof(cmd), &m_STC_Ui_Send.Ctrl.Auto, sizeof(m_STC_Ui_Send.Ctrl.Auto));
        xQueueSend(m_eventQueue_ProcessCmd_Ctrl, buf, portMAX_DELAY);
    }   break;
    case EN_CMD_UI::UI_CMD_CTRL_PROG:{
        uint8_t buf[0x10] = {0};
        uint16_t len = sizeof(cmd) + sizeof(m_STC_Ui_Send.Ctrl.Prog);
        memcpy(buf, &len, sizeof(len));
        memcpy(buf + sizeof(len), &cmd, sizeof(cmd));
        memcpy(buf + sizeof(len) + sizeof(cmd), &m_STC_Ui_Send.Ctrl.Prog, sizeof(m_STC_Ui_Send.Ctrl.Prog));
        xQueueSend(m_eventQueue_ProcessCmd_Ctrl, buf, portMAX_DELAY);
    }   break;
    case EN_CMD_UI::UI_CMD_CTRL_BAT:{
        uint8_t buf[0x10] = {0};
        uint16_t len = sizeof(cmd) + sizeof(m_STC_Ui_Send.Ctrl.Bat);
        memcpy(buf, &len, sizeof(len));
        memcpy(buf + sizeof(len), &cmd, sizeof(cmd));
        memcpy(buf + sizeof(len) + sizeof(cmd), &m_STC_Ui_Send.Ctrl.Bat, sizeof(m_STC_Ui_Send.Ctrl.Bat));
        xQueueSend(m_eventQueue_ProcessCmd_Ctrl, buf, portMAX_DELAY);
    }   break;
    case EN_CMD_UI::UI_CMD_STATUS:
        break;

    case EN_CMD_UI::UI_CMD_LCD_PAGE:{
        uint8_t buf[0x10] = {0};
        uint16_t len = sizeof(cmd) + sizeof(EN_LCD_PAGE);
        uint8_t currentPage = g_custom_ui->GetCurrentScreen();
        memcpy(buf, &len, sizeof(len));
        memcpy(buf + sizeof(len), &cmd, sizeof(cmd));
        memcpy(buf + sizeof(len) + sizeof(cmd), &currentPage, sizeof(EN_LCD_PAGE));
        xQueueSend(m_eventQueue_ProcessCmd_Ctrl, buf, portMAX_DELAY);
    }   break;
    case EN_CMD_UI::UI_CMD_FILE_RDY:
        xQueueSend(m_eventQueue_ProcessCmd_File, &cmd, portMAX_DELAY);
        break;
    case EN_CMD_UI::UI_CMD_FILE_DOWNLOAD:
        xQueueSend(m_eventQueue_ProcessCmd_File, &cmd, portMAX_DELAY);
        break;
    case EN_CMD_UI::UI_CMD_FILE_FINISH:
        xQueueSend(m_eventQueue_ProcessCmd_File, &cmd, portMAX_DELAY);
        break;
    case EN_CMD_UI::UI_CMD_ACK:
        xQueueSend(m_eventQueue_ProcessCmd_File, &cmd, portMAX_DELAY);
        break;
    case EN_CMD_UI::UI_CMD_NACK:
        xQueueSend(m_eventQueue_ProcessCmd_File, &cmd, portMAX_DELAY);
        break;
    default: break;
    }
}

void Controller::RecvData()
{
    if(!m_serial) return;

    while(m_serial->available())
    {
        m_queue->Insert(m_serial->read());
    }
}

int Controller::SendData_File(uint8_t cmd)
{
    if(!m_serial) return SOCKET_ERROR;
    int iRet = SOCKET_ERROR;

    switch (cmd)
    {
    case EN_CMD_UI::UI_CMD_FILE_RDY:
    {
        uint8_t frame[FRAME_MAXBUFSIZE] = { 0, };
        uint16_t index_frame = 0;
        uint16_t crc = 0;
        size_t size_message = sizeof(uint8_t) + sizeof(STC_FILE_INFO);
        uint8_t cmd = EN_CMD_UI::UI_CMD_FILE_RDY;

        memset(m_STC_Comm_HDLC_Send.Frame.Message, 0, sizeof(uint8_t) * FRAME_MAXBUFSIZE);
        m_STC_Comm_HDLC_Send.Frame.Start = HDLC_START_BIT;
        //m_STC_Comm_HDLC_Send.Frame.Message = new uint8_t[size_message];
        //memset(m_STC_Comm_HDLC_Send.Frame.Message, 0, size_message);
        memcpy(m_STC_Comm_HDLC_Send.Frame.Message, &cmd, sizeof(cmd));
        memcpy(m_STC_Comm_HDLC_Send.Frame.Message + sizeof(cmd), &m_STC_File_Info_Send, sizeof(STC_FILE_INFO));
        crc = CalCRC((UINT8*)m_STC_Comm_HDLC_Send.Frame.Message, size_message, CRC_SEED);
        memcpy(&(m_STC_Comm_HDLC_Send.Frame.Crc), &crc, sizeof(crc));
        m_STC_Comm_HDLC_Send.Frame.Stop = HDLC_STOP_BIT;
        ByteStuffing_Frame_MOSI(&m_STC_Comm_HDLC_Send, frame, &index_frame, size_message);

        m_serial->write(reinterpret_cast<char*>(frame), ++index_frame);
        m_serial->flush();
    }
        break;

    case EN_CMD_UI::UI_CMD_FILE_FINISH:
    {
        uint8_t frame[FRAME_MAXBUFSIZE] = { 0, };
        uint16_t index_frame = 0;
        uint16_t crc = 0;
        size_t size_message = sizeof(uint8_t);
        uint8_t cmd = EN_CMD_UI::UI_CMD_FILE_FINISH;

        memset(m_STC_Comm_HDLC_Send.Frame.Message, 0, sizeof(uint8_t) * FRAME_MAXBUFSIZE);
        m_STC_Comm_HDLC_Send.Frame.Start = HDLC_START_BIT;
        //m_STC_Comm_HDLC_Send.Frame.Message = new uint8_t[size_message];
        //memset(m_STC_Comm_HDLC_Send.Frame.Message, 0, size_message);
        memcpy(m_STC_Comm_HDLC_Send.Frame.Message, &cmd, sizeof(cmd));
        crc = CalCRC((UINT8*)m_STC_Comm_HDLC_Send.Frame.Message, (UINT16)size_message, CRC_SEED);
        memcpy(&(m_STC_Comm_HDLC_Send.Frame.Crc), &crc, sizeof(crc));
        m_STC_Comm_HDLC_Send.Frame.Stop = HDLC_STOP_BIT;
        ByteStuffing_Frame_MOSI(&m_STC_Comm_HDLC_Send, frame, &index_frame, size_message);

        m_serial->write(reinterpret_cast<char*>(frame), ++index_frame);
        m_serial->flush();
    }
        break;

    case EN_CMD_UI::UI_CMD_FILE_DOWNLOAD:
    {
        uint8_t frame[FRAME_MAXBUFSIZE] = { 0, };
        uint16_t index_frame = 0;
        uint16_t crc = 0;
        size_t size_message = sizeof(uint8_t) + sizeof(STC_FILE_BUF);
        uint8_t cmd = EN_CMD_UI::UI_CMD_FILE_DOWNLOAD;

        memset(m_STC_Comm_HDLC_Send.Frame.Message, 0, sizeof(uint8_t) * FRAME_MAXBUFSIZE);
        m_STC_Comm_HDLC_Send.Frame.Start = HDLC_START_BIT;
        //m_STC_Comm_HDLC_Send.Frame.Message = new uint8_t[size_message];
        //memset(m_STC_Comm_HDLC_Send.Frame.Message, 0, size_message);
        memcpy(m_STC_Comm_HDLC_Send.Frame.Message, &cmd, sizeof(cmd));
        memcpy(m_STC_Comm_HDLC_Send.Frame.Message + sizeof(cmd), &m_STC_File_Buf_Send, sizeof(STC_FILE_BUF));
        crc = CalCRC((UINT8*)m_STC_Comm_HDLC_Send.Frame.Message, (UINT16)size_message, CRC_SEED);
        memcpy(&(m_STC_Comm_HDLC_Send.Frame.Crc), &crc, sizeof(crc));
        m_STC_Comm_HDLC_Send.Frame.Stop = HDLC_STOP_BIT;
        ByteStuffing_Frame_MOSI(&m_STC_Comm_HDLC_Send, frame, &index_frame, size_message);
 
        m_serial->write(reinterpret_cast<char*>(frame), ++index_frame);
        m_serial->flush();

    }
        break;

    case EN_CMD_UI::UI_CMD_ACK:
        break;

    case EN_CMD_UI::UI_CMD_NACK:
    {
        uint8_t frame[FRAME_MAXBUFSIZE] = { 0, };
        uint16_t index_frame = 0;
        uint16_t crc = 0;
        size_t size_message = sizeof(uint8_t);
        uint8_t cmd = EN_CMD_UI::UI_CMD_NACK;

        memset(m_STC_Comm_HDLC_Send.Frame.Message, 0, sizeof(uint8_t) * FRAME_MAXBUFSIZE);
        m_STC_Comm_HDLC_Send.Frame.Start = HDLC_START_BIT;
        //m_STC_Comm_HDLC_Send.Frame.Message = new uint8_t[size_message];
        //memset(m_STC_Comm_HDLC_Send.Frame.Message, 0, size_message);
        memcpy(m_STC_Comm_HDLC_Send.Frame.Message, &cmd, sizeof(cmd));
        crc = CalCRC((UINT8*)m_STC_Comm_HDLC_Send.Frame.Message, (UINT16)size_message, CRC_SEED);
        memcpy(&(m_STC_Comm_HDLC_Send.Frame.Crc), &crc, sizeof(crc));
        m_STC_Comm_HDLC_Send.Frame.Stop = HDLC_STOP_BIT;
        ByteStuffing_Frame_MOSI(&m_STC_Comm_HDLC_Send, frame, &index_frame, size_message);

        m_serial->write(reinterpret_cast<char*>(frame), ++index_frame);
        m_serial->flush();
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

    return iRet;
}

int Controller::SendData_Ctrl(uint8_t *buf, uint16_t len)
{
    if(!m_serial) return SOCKET_ERROR;
    int iRet = SOCKET_ERROR;

    uint8_t frame[FRAME_MAXBUFSIZE] = { 0, };
    uint16_t index_frame = 0;
    uint16_t crc = 0;
    size_t size_message = len;
    uint8_t cmd = EN_CMD_UI::UI_CMD_STATUS;

    memset(m_STC_Comm_HDLC_Send.Frame.Message, 0, sizeof(uint8_t) * FRAME_MAXBUFSIZE);
    m_STC_Comm_HDLC_Send.Frame.Start = HDLC_START_BIT;
    //m_STC_Comm_HDLC_Send.Frame.Message = new uint8_t[size_message];
    //memset(m_STC_Comm_HDLC_Send.Frame.Message, 0, size_message);
    memcpy(m_STC_Comm_HDLC_Send.Frame.Message, buf, size_message);
    crc = CalCRC((UINT8*)m_STC_Comm_HDLC_Send.Frame.Message, size_message, CRC_SEED);
    memcpy(&(m_STC_Comm_HDLC_Send.Frame.Crc), &crc, sizeof(crc));
    m_STC_Comm_HDLC_Send.Frame.Stop = HDLC_STOP_BIT;
    ByteStuffing_Frame_MOSI(&m_STC_Comm_HDLC_Send, frame, &index_frame, size_message);

    m_serial->write(reinterpret_cast<char*>(frame), ++index_frame);
    //m_serial->flush();

    // if(m_STC_Comm_HDLC_Send.Frame.Message)
    // {
    //     delete[] m_STC_Comm_HDLC_Send.Frame.Message;
    //     m_STC_Comm_HDLC_Send.Frame.Message = nullptr;
    // }

    return iRet;
}

void Controller::ProcessCommbuf(uint8_t* TempBuf, uint8_t* ByteStuffingBuf)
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
        //Serial.println("crc ok MCU");
        m_STC_Comm_HDLC_Recv_QueueData[m_idx_QueueData] = STC_Comm_HDLC_Recv;
        xQueueSend(m_eventQueue_ProcessRecvData, &m_idx_QueueData, portMAX_DELAY);
        if(++m_idx_QueueData >= 20) m_idx_QueueData = 0;
    }else{
        Serial.println("crc error MCU");
    }

    m_queue->Delete((uint16_t)framesize);
}

void Controller::ProcessRecvData()
{
    uint8_t idx = 0;
    if(xQueueReceive(m_eventQueue_ProcessRecvData, &idx, portMAX_DELAY)){
        m_STC_Comm_HDLC_Recv = m_STC_Comm_HDLC_Recv_QueueData[idx];

        // cmd 파싱
        uint8_t cmd = 0;
        memcpy(&cmd, m_STC_Comm_HDLC_Recv.Frame.Message, sizeof(cmd));
        switch(cmd)
        {
        case EN_CMD_UI::UI_CMD_VER:{
            memcpy(&m_STC_Ver_Info_Recv, m_STC_Comm_HDLC_Recv.Frame.Message + sizeof(cmd), sizeof(STC_VER_INFO));
            uint8_t buf[2] = {0};
            buf[0] = EN_CMD_UI::UI_CMD_FILE_NAME;
            buf[1] = EN_SEL_FILE::FILE_SEL_06A;
            SendData_Ctrl(buf, sizeof(buf));
            buf[1] = EN_SEL_FILE::FILE_SEL_12A;
            SendData_Ctrl(buf, sizeof(buf));
            buf[1] = EN_SEL_FILE::FILE_SEL_18A;
            SendData_Ctrl(buf, sizeof(buf));
        }   break;

        case EN_CMD_UI::UI_CMD_CTRL:
            g_custom_ui->SetisDisplayedData(static_cast<uint32_t>(SCREEN_NUMBER::MAIN), false);
            break;

        case EN_CMD_UI::UI_CMD_CTRL_MANUAL:
            g_custom_ui->SetisDisplayedData(static_cast<uint32_t>(SCREEN_NUMBER::MANUAL), false);
            break;

        case EN_CMD_UI::UI_CMD_CTRL_AUTO:
            g_custom_ui->SetisDisplayedData(static_cast<uint32_t>(SCREEN_NUMBER::AUTO), false);
            break;

        case EN_CMD_UI::UI_CMD_CTRL_PROG:
            g_custom_ui->SetisDisplayedData(static_cast<uint32_t>(SCREEN_NUMBER::PROG), false);
            break;

        case EN_CMD_UI::UI_CMD_CTRL_BAT:
            g_custom_ui->SetisDisplayedData(static_cast<uint32_t>(SCREEN_NUMBER::BAT), false);
            break;

        case EN_CMD_UI::UI_CMD_STATUS:
            memcpy(&(m_STC_Ui_Recv), m_STC_Comm_HDLC_Recv.Frame.Message + sizeof(cmd), sizeof(STC_UI));
            g_user->SetSTC_Ui_Recv(&m_STC_Ui_Recv);
            break;  

        case EN_CMD_UI::UI_CMD_COUNT:{
            uint16_t curr = 0, total = 0;
            memcpy(&curr, m_STC_Comm_HDLC_Recv.Frame.Message + sizeof(cmd), sizeof(uint16_t));
            memcpy(&total, m_STC_Comm_HDLC_Recv.Frame.Message + sizeof(cmd) + sizeof(uint16_t), sizeof(uint16_t));
            g_custom_ui->SetcntProduction_Curr(curr);
            g_custom_ui->SetcntProduction_Total(total);
        }   break;

        case EN_CMD_UI::UI_CMD_LCD_PAGE:{
            EN_LCD_PAGE page = EN_LCD_PAGE(0);
            memcpy(&page, m_STC_Comm_HDLC_Recv.Frame.Message + sizeof(cmd), sizeof(EN_LCD_PAGE));
            if(page != EN_LCD_PAGE::LCD_PAGE_RETURN)
                g_custom_ui->SetBeforeScreen(g_custom_ui->GetCurrentScreen());
            g_custom_ui->SetCurrentScreen(page);
            g_custom_ui->SendCmdToQueue(static_cast<uint16_t>(Custom_UI::CUI_CMD::CUI_CMD_PAGE));
        }   break;

        case EN_CMD_UI::UI_CMD_FILE_NAME:{
            STC_FILE_INFO tmpFileInfo;
            memset(&tmpFileInfo, 0, sizeof(tmpFileInfo));
            memcpy(&tmpFileInfo, m_STC_Comm_HDLC_Recv.Frame.Message + sizeof(cmd), sizeof(tmpFileInfo));
            m_Uploaded_Files_Info_Recv[tmpFileInfo.Sel] = tmpFileInfo;   
        }   break;

        case EN_CMD_UI::UI_CMD_MSG:{
            char buf[0x40];
            uint8_t idx = 0;
            memcpy(&buf, m_STC_Comm_HDLC_Recv.Frame.Message + sizeof(cmd), sizeof(buf));
            while(idx < 0x40 && buf[idx] != 0){
                m_queue_Log->Insert(buf[idx++]);
                vTaskDelay(1);
            }
            g_custom_ui->SendCmdToQueue(static_cast<uint16_t>(Custom_UI::CUI_CMD::CUI_CMD_MSG));
        }   break;

        case EN_CMD_UI::UI_CMD_MSG_CLEAR:
            g_custom_ui->SendCmdToQueue(static_cast<uint16_t>(Custom_UI::CUI_CMD::CUI_CMD_MSG_CLEAR));
            break;

        case EN_CMD_UI::UI_CMD_FILE_RDY:
            memcpy(&(m_UpdateFilePage_Remain), m_STC_Comm_HDLC_Recv.Frame.Message + sizeof(cmd), sizeof(size_t));
            ProcessData_File_Info();
            break;

        case EN_CMD_UI::UI_CMD_FILE_FINISH:
            ProcessData_Finish();
            break;

        case EN_CMD_UI::UI_CMD_FILE_DOWNLOAD:
            memcpy(&(m_STC_File_Ack_Recv), m_STC_Comm_HDLC_Recv.Frame.Message + sizeof(cmd), sizeof(STC_FILE_ACK));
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
        m_CntTimeout_HeartBeat = 0;
    }
}

void Controller::ProcessCmd_File()
{
    uint8_t cmd;
    if (xQueueReceive(m_eventQueue_ProcessCmd_File, &cmd, portMAX_DELAY)) {
        SendData_File(cmd);
    }
}

void Controller::ProcessCmd_Ctrl()
{
    uint8_t buf[0x40];
    if (xQueueReceive(m_eventQueue_ProcessCmd_Ctrl, buf, portMAX_DELAY)) {
        uint16_t len = 0;
        memcpy(&len, buf, sizeof(uint16_t));
        SendData_Ctrl(buf + sizeof(uint16_t), len);
    }
}

void Controller::ProcessData_File_Info()
{
    switch(m_STC_File_Info_Send.Sel)
    {
    case EN_SEL_FILE::FILE_SEL_MCU:
    {
        g_user->SetUpdateFilePage_Remain(m_UpdateFilePage_Remain);
        g_user->SetCmd(EN_CMD_UI::UI_CMD_FILE_RDY);
    }
        break;
    case EN_SEL_FILE::FILE_SEL_06A:
    {
        g_user->SetUpdateFilePage_Remain(m_UpdateFilePage_Remain);
        g_user->SetCmd(EN_CMD_UI::UI_CMD_FILE_RDY);
    }
        break;
    case EN_SEL_FILE::FILE_SEL_12A:
    {
        g_user->SetUpdateFilePage_Remain(m_UpdateFilePage_Remain);
        g_user->SetCmd(EN_CMD_UI::UI_CMD_FILE_RDY);
    }
        break;
    case EN_SEL_FILE::FILE_SEL_18A:
    {
        g_user->SetUpdateFilePage_Remain(m_UpdateFilePage_Remain);
        g_user->SetCmd(EN_CMD_UI::UI_CMD_FILE_RDY);
    }
        break;
    case EN_SEL_FILE::FILE_SEL_LOG:
        break;
    default:
        break;
    }
}

void Controller::ProcessData_File_Buf()
{
    // Serial.print("From MCU : ");
    // Serial.println(m_STC_File_Buf_Recv.Add);.
    switch(m_STC_File_Info_Send.Sel)
    {
    case EN_SEL_FILE::FILE_SEL_MCU:
    {
        g_user->SetSTC_File_Ack_Send(&m_STC_File_Ack_Recv);
        g_user->SetCmd(EN_CMD_UI::UI_CMD_FILE_DOWNLOAD);
    }
        break;
    case EN_SEL_FILE::FILE_SEL_06A:
    {
        g_user->SetSTC_File_Ack_Send(&m_STC_File_Ack_Recv);
        g_user->SetCmd(EN_CMD_UI::UI_CMD_FILE_DOWNLOAD);
    }
        break;
    case EN_SEL_FILE::FILE_SEL_12A:
    {
        g_user->SetSTC_File_Ack_Send(&m_STC_File_Ack_Recv);
        g_user->SetCmd(EN_CMD_UI::UI_CMD_FILE_DOWNLOAD);
    }
        break;
    case EN_SEL_FILE::FILE_SEL_18A:
    {
        g_user->SetSTC_File_Ack_Send(&m_STC_File_Ack_Recv);
        g_user->SetCmd(EN_CMD_UI::UI_CMD_FILE_DOWNLOAD);
    }
        break;
    case EN_SEL_FILE::FILE_SEL_LOG:
        break;
    default:
        break;
    }
}

void Controller::ProcessData_File_Nack()
{
    g_user->SetCmd(EN_CMD_UI::UI_CMD_NACK);
}

void Controller::ProcessData_Finish()
{
    g_user->SetCmd(EN_CMD_UI::UI_CMD_FILE_FINISH);
}

void Controller::MonitoringHeartBeat()
{
    if(m_CntTimeout_HeartBeat >= TIMEOUT_HEARTBEAT){
        m_isConnected_Controller = false;
        SetCmd(EN_CMD_UI::UI_CMD_VER);
    }else{
        m_CntTimeout_HeartBeat++;
        m_isConnected_Controller = true;
    }
}

void Controller::ByteStuffing_Frame_MOSI(STC_COMM_HDLC_SEND* SendData, uint8_t* frame, uint16_t* index_frame, uint16_t size)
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

uint16_t Controller::CalCRC(uint8_t *cBuf, uint16_t nLen, uint16_t nSeed)
{
    UINT16 i, nRet = nSeed;

    for (i=0; i<nLen; i++)
        nRet = (nRet << 8) ^ CRC_TABLE[((nRet >>8) & 0xff) ^ cBuf[i]];

    return nRet;
}

Queue* Controller::GetQueue()
{
    return m_queue;
}

Queue* Controller::GetQueueLog()
{
    return m_queue_Log;
}

const STC_VER_INFO Controller::GetSTC_Ver_Info_Recv()
{
    return m_STC_Ver_Info_Recv;
}

const STC_UI Controller::GetSTC_Ui_Recv()
{
    return m_STC_Ui_Recv;
}

const STC_FILE_INFO Controller::GetUploaded_Files_Info_Recv(EN_SEL_FILE sel)
{
    return m_Uploaded_Files_Info_Recv[sel];
}

const bool Controller::GetisConnected_Controller()
{
    return m_isConnected_Controller;
}

void Controller::SetSTC_File_Info_Send(STC_FILE_INFO *buf)
{
    memcpy(&m_STC_File_Info_Send, buf, sizeof(STC_FILE_INFO));
}

void Controller::SetSTC_File_Buf_Send(STC_FILE_BUF *buf)
{
    memcpy(&m_STC_File_Buf_Send, buf, sizeof(STC_FILE_BUF));
}

void Controller::SetSTC_File_Ack_Recv(STC_FILE_ACK *buf)
{
    memcpy(&m_STC_File_Ack_Recv, buf, sizeof(STC_FILE_ACK));
}

void Controller::SetUpdateFilePage_Remain(size_t page)
{
    m_UpdateFilePage_Remain = page;
}
