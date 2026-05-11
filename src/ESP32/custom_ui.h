#ifndef CUSTOM_UI_H
#define CUSTOM_UI_H

#include <WString.h>
#include <freertos/FreeRTOS.h>
#include <freertos/queue.h>
#include "define_public.h"
#include "comm_protocol.h"

class Custom_UI
{
public:
    enum class CUI_CMD : uint16_t
    {
        CUI_CMD_NONE, 
        CUI_CMD_SYSTEM_START,
        CUI_CMD_DISPLAY,
        CUI_CMD_CONNECT_WIFI,
        CUI_CMD_CONNECT_HOST,
        CUI_CMD_SEARCH_WIFI,
        CUI_CMD_SEARCH_HOST,
        CUI_CMD_LOAD_CONFIG,
        CUI_CMD_SAVE_CONFIG,
        CUI_CMD_RECV_CLIENTID,
        CUI_CMD_START_LCD_UPDATE,
        CUI_CMD_STOP_LCD_UPDATE,
        CUI_CMD_PAGE,
        CUI_CMD_MSG,
        CUI_CMD_MSG_CLEAR,
        CUI_CMD_LEN
    };

    enum class SCALEDDATA
    {
        STATE,
        TEMPSYS,
        TEMPBAT,
        VOLTBAT,
        CAPBAT,
        LEN
    };

    typedef struct
    {
        lv_obj_t* screen;
        lv_scr_load_anim_t anim_type;
        uint32_t time;
        uint32_t delay;
    } ScreenAnimReq;

public:
    Custom_UI();
    ~Custom_UI();

private:
    uint16_t m_CUICmd_MainLoop;
    uint16_t m_timercnt_display;
    double m_ArrScaledData[static_cast<uint16_t>(SCALEDDATA::LEN)];

    uint8_t m_CurrentScreen;
    uint8_t m_BeforeScreen; 
    unsigned char m_LCD_Duty;
    bool m_Debug_Status;    // 0:user, 1:debug
    bool m_log_auto_follow;
    bool m_log_user_scrolled;

    String m_strOptions_WiFiID;
    String m_strOptions_HostIP;
    String m_strRecvData;

    // controller data
    uint16_t m_cntProduction_Curr;
    uint16_t m_cntProduction_Total;
    uint8_t m_updateProgress;
    uint16_t m_cntLine_LogData;
    bool m_isDisplayedData[static_cast<uint32_t>(SCREEN_NUMBER::LEN)];

    // anim queue
    static ScreenAnimReq m_anim_queue[10];
    static int m_head_anim_queue;
    static int m_tail_anim_queue;
    static bool m_anim_running;
    static uint32_t m_anim_end_time;

    // Main Loop event queue
    QueueHandle_t m_eventQueue_ProcessCmd;
public:
    void Init();
    void MainLoop();
    void SendCmdToQueue(uint16_t cmd);
    void ScalingData();
    void DisplayData();
    void LoadConfigData();
    void SaveConfigData();
    void ProcLogData(uint8_t cmd);

    // anim queue
    bool enqueue_anim_obj(lv_obj_t* scr, lv_scr_load_anim_t anim, uint32_t time, uint32_t delay);
    bool enqueue_anim_enum(EN_LCD_PAGE scr, lv_scr_load_anim_t anim, uint32_t time, uint32_t delay);
    bool dequeue_anim(ScreenAnimReq* out);
    void process_anim_queue();
    void update_anim_state();

    // Getter Setter
    uint8_t GetCurrentScreen();
    uint8_t GetLCDDuty();
    bool GetDebugStatus();
    void SetCUICmd_MainLoop(uint16_t cmd);
    void SetCurrentScreen(uint8_t num);
    void SetBeforeScreen(uint8_t num);
    void SetLCDDuty(uint8_t val);
    void SetDebugStatus(bool stat);
    void SetLogAutoFollow(bool stat);
    void SetLogUserScrolled(bool stat);
    void SetOptionsWiFiID(String str);
    void SetOptionsHostIP(String str);
    void SetRecvData(String str);
    void SetcntProduction_Curr(uint16_t val);
    void SetcntProduction_Total(uint16_t val);
    void SetupdateProgress(uint8_t val);
    void SetisDisplayedData(uint32_t screen, bool state);
};

extern Custom_UI *g_custom_ui;
#endif