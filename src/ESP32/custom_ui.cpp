#include "custom_ui.h"
#include "user.h"
#include "controller.h"
#include "custom_wifi.h"
#include "queue.h"
#include "lgfx_conf.h"
#include "ui.h"
#include <Arduino.h>
#include <stdlib.h>

Custom_UI::ScreenAnimReq Custom_UI::m_anim_queue[10] = { 0 };
int Custom_UI::m_head_anim_queue = 0;
int Custom_UI::m_tail_anim_queue = 0;
bool Custom_UI::m_anim_running = false;
uint32_t Custom_UI::m_anim_end_time = 0;

Custom_UI::Custom_UI()
    : m_CUICmd_MainLoop(0)
    , m_timercnt_display(0)
    , m_CurrentScreen(0)
    , m_BeforeScreen(0)
    , m_LCD_Duty(255)
    , m_Debug_Status(false)
    , m_log_auto_follow(true)
    , m_log_user_scrolled(false)
    , m_cntProduction_Curr(0)
    , m_cntProduction_Total(0)
    , m_updateProgress(0)
    , m_cntLine_LogData(0)
{
    Init();
}

Custom_UI::~Custom_UI()
{

}

// 멤버함수
void Custom_UI::Init()
{
    memset(m_isDisplayedData, 0, sizeof(m_isDisplayedData));
    m_eventQueue_ProcessCmd = xQueueCreate(20, sizeof(uint8_t));
    SendCmdToQueue(static_cast<uint16_t>(CUI_CMD::CUI_CMD_SYSTEM_START));
}

void Custom_UI::MainLoop()
{
    // event queue
    uint8_t cmd;
    if (xQueueReceive(m_eventQueue_ProcessCmd, &cmd, 0)){
        switch((CUI_CMD)cmd){
        case CUI_CMD::CUI_CMD_SYSTEM_START:
            ProcLogData(0);
            break;
        case CUI_CMD::CUI_CMD_DISPLAY:
            break;
        case CUI_CMD::CUI_CMD_LOAD_CONFIG:
            LoadConfigData();
            break;
        case CUI_CMD::CUI_CMD_SAVE_CONFIG:
            SaveConfigData();
            break;
        case CUI_CMD::CUI_CMD_RECV_CLIENTID:{
            uint32_t clientID = g_user->GetclientID();
            String strclientID = String(clientID);
            lv_label_set_text(ui_LabelClientIDMain, strclientID.c_str());
            lv_label_set_text(ui_LabelClientIDManual, strclientID.c_str());
            lv_label_set_text(ui_LabelClientIDAuto, strclientID.c_str());
            lv_label_set_text(ui_LabelClientIDProg, strclientID.c_str());
            lv_label_set_text(ui_LabelClientIDBat, strclientID.c_str());
            lv_label_set_text(ui_LabelClientIDLog, strclientID.c_str());
        }   break;
        case CUI_CMD::CUI_CMD_START_LCD_UPDATE:{
            enqueue_anim_obj(ui_ScreenUpdating, LV_SCR_LOAD_ANIM_FADE_ON, 300, 200);
            lv_timer_pause(g_reft_timer);
        }   break;
        case CUI_CMD::CUI_CMD_STOP_LCD_UPDATE:{
            lv_timer_resume(g_reft_timer);
            enqueue_anim_enum((EN_LCD_PAGE)m_CurrentScreen, LV_SCR_LOAD_ANIM_FADE_ON, 300, 200);
        }   break;
        case CUI_CMD::CUI_CMD_PAGE:{    // 특정 화면으로 이동
            if(m_CurrentScreen == EN_LCD_PAGE::LCD_PAGE_RETURN){
                //lv_screen_load_anim(screens[m_BeforeScreen], LV_SCR_LOAD_ANIM_FADE_ON, 300, 200, false);
                enqueue_anim_enum((EN_LCD_PAGE)m_BeforeScreen, LV_SCR_LOAD_ANIM_FADE_ON, 300, 200);
                SetCurrentScreen(m_BeforeScreen);
            }else{
                //lv_screen_load_anim(screens[m_CurrentScreen], LV_SCR_LOAD_ANIM_FADE_ON, 300, 200, false);
                enqueue_anim_enum((EN_LCD_PAGE)m_CurrentScreen, LV_SCR_LOAD_ANIM_FADE_ON, 300, 200);
            }
        }   break;
        case CUI_CMD::CUI_CMD_MSG:
            ProcLogData(2);
            break;
        case CUI_CMD::CUI_CMD_MSG_CLEAR:
            ProcLogData(1);
            break;
        default:
            break;
        }
    }

    // Display Data
    if(++m_timercnt_display >= 100){
        DisplayData();
        m_timercnt_display = 0;
    }

    // Screen Animation Queue
    update_anim_state();   // 완료 체크
    process_anim_queue();  // 다음 실행
}

void Custom_UI::SendCmdToQueue(uint16_t cmd)
{
    m_CUICmd_MainLoop = cmd;
    xQueueSend(m_eventQueue_ProcessCmd, &m_CUICmd_MainLoop, portMAX_DELAY);
}

void Custom_UI::ScalingData()
{ 
    STC_UI STC_Ui_Recv = g_controller->GetSTC_Ui_Recv();

    m_ArrScaledData[static_cast<uint16_t>(SCALEDDATA::STATE)] = STC_Ui_Recv.Status.State;
    m_ArrScaledData[static_cast<uint16_t>(SCALEDDATA::TEMPSYS)] = (double)STC_Ui_Recv.Status.TempSys / (double)10;
    m_ArrScaledData[static_cast<uint16_t>(SCALEDDATA::TEMPBAT)] = (double)STC_Ui_Recv.Status.TempBat / (double)10;
    m_ArrScaledData[static_cast<uint16_t>(SCALEDDATA::VOLTBAT)] = (double)STC_Ui_Recv.Status.VoltBat / (double)1000;
    m_ArrScaledData[static_cast<uint16_t>(SCALEDDATA::CAPBAT)] = STC_Ui_Recv.Status.CapBat;
}

void Custom_UI::DisplayData()
{
    switch(m_CurrentScreen){
    case static_cast<uint16_t>(SCREEN_NUMBER::MAIN):
    {
        STC_UI STC_Ui_Recv = g_controller->GetSTC_Ui_Recv();
        char buf[0x10] = {0};
        String strBatteryLevel = String((uint32_t)m_ArrScaledData[static_cast<uint16_t>(SCALEDDATA::CAPBAT)]) + "%";
        sprintf(buf, "%.1lf", m_ArrScaledData[static_cast<uint16_t>(SCALEDDATA::VOLTBAT)]);
        String strBatteryVolt = String(buf) + "V";
        sprintf(buf, "%.1lf", m_ArrScaledData[static_cast<uint16_t>(SCALEDDATA::TEMPSYS)]);
        String strSysTemp = String(buf) + "°C";
        sprintf(buf, "%d / %d", m_cntProduction_Curr, m_cntProduction_Total);
        String strFileInfo_06A = String((char*)(g_controller->GetUploaded_Files_Info_Recv(EN_SEL_FILE::FILE_SEL_06A).FileName));
        String strFileInfo_12A = String((char*)(g_controller->GetUploaded_Files_Info_Recv(EN_SEL_FILE::FILE_SEL_12A).FileName));
        String strFileInfo_18A = String((char*)(g_controller->GetUploaded_Files_Info_Recv(EN_SEL_FILE::FILE_SEL_18A).FileName));
        String strcntProduction = String(buf);
        lv_color_t color_text[2] = {{0xFF,0xFF,0xFF}, {0x00,0x00,0xFF}};
        lv_color_t color_panel[2] = {{0x00,0x00,0xFF}, {0x00,0xFF,0x00}};
        bool isConnected_Controller = g_controller->GetisConnected_Controller();

        // 배터리 용량
        if(m_ArrScaledData[static_cast<uint16_t>(SCALEDDATA::CAPBAT)] > 60){    
            lv_obj_set_style_bg_color(ui_LabelBatteryLevelMain, lv_color_hex(0x00FF00), LV_PART_MAIN);
            lv_obj_set_style_bg_grad_color(ui_LabelBatteryLevelMain, lv_color_hex(0x223A15), LV_PART_MAIN);
        }else if(m_ArrScaledData[static_cast<uint16_t>(SCALEDDATA::CAPBAT)] > 30){
            lv_obj_set_style_bg_color(ui_LabelBatteryLevelMain, lv_color_hex(0xFF7309), LV_PART_MAIN);
            lv_obj_set_style_bg_grad_color(ui_LabelBatteryLevelMain, lv_color_hex(0x522D00), LV_PART_MAIN);
        }else{
            lv_obj_set_style_bg_color(ui_LabelBatteryLevelMain, lv_color_hex(0xFF0000), LV_PART_MAIN);
            lv_obj_set_style_bg_grad_color(ui_LabelBatteryLevelMain, lv_color_hex(0x470000), LV_PART_MAIN);
        }
        lv_label_set_text(ui_LabelBatteryLevelMain, strBatteryLevel.c_str());

        // 배터리 전압
        if(m_ArrScaledData[static_cast<uint16_t>(SCALEDDATA::VOLTBAT)] < 10.0){
            static bool flicker_batvolt = false;
            lv_color_t color_bg[2] = {{0x00,0x00,0xFF}, {0x00,0xFF,0x00}};
            lv_color_t color_bg_grad[2] = {{0x00,0x00,0x47}, {0x15,0x3A,0x22}};
            lv_obj_set_style_bg_color(ui_LabelBatteryVoltMain, color_bg[flicker_batvolt], LV_PART_MAIN);
            lv_obj_set_style_bg_grad_color(ui_LabelBatteryVoltMain, color_bg_grad[flicker_batvolt], LV_PART_MAIN);
            flicker_batvolt = !flicker_batvolt;
        }else{
            lv_obj_set_style_bg_color(ui_LabelBatteryVoltMain, lv_color_hex(0x00FF00), LV_PART_MAIN);
            lv_obj_set_style_bg_grad_color(ui_LabelBatteryVoltMain, lv_color_hex(0x223A15), LV_PART_MAIN);
        }    
        lv_label_set_text(ui_LabelBatteryVoltMain, strBatteryVolt.c_str());

        // 시스템 온도
        lv_label_set_text(ui_LabelInternalTempMain, strSysTemp.c_str());

        // 양산 개수
        lv_label_set_text(ui_LabelBatteryProductionQuantityMain, strcntProduction.c_str());

        // 연결 상태
        lv_obj_set_style_bg_color(ui_PanelStatusOfConnectedToControllerMain, color_panel[isConnected_Controller], LV_PART_MAIN);

        // WiFi Status
        switch(g_custom_wifi->getState_WiFi()){
        case ARDUINO_EVENT_WIFI_STA_CONNECTED:
            lv_image_set_src(ui_ImageWiFiStateMain, &ui_img_77476529);
            break;
        case ARDUINO_EVENT_WIFI_STA_DISCONNECTED:
            lv_image_set_src(ui_ImageWiFiStateMain, &ui_img_99699691);
            break;

        case ARDUINO_EVENT_WIFI_STA_GOT_IP:{
            static const lv_image_dsc_t* arr_img_dsc[5] = {&ui_img_77476529, &ui_img_102207248, &ui_img_950027538, &ui_img_1164275333, &ui_img_915105749};
            lv_image_set_src(ui_ImageWiFiStateMain, arr_img_dsc[g_custom_wifi->GetRSSILevelWiFi()]);
        }   break;
        default: 
            break;
        }

        // Screen 버튼
        lv_obj_set_style_text_color(ui_ButtonMoveToScreenManualMain, 
                                    color_text[STC_Ui_Recv.Ctrl.Flag.Bits.Mode == EN_FIX_RUN_MODE::RUN_SEL_MANUAL],
                                    LV_PART_MAIN);
        lv_obj_set_style_text_color(ui_ButtonMoveToScreenAutoMain, 
                                    color_text[STC_Ui_Recv.Ctrl.Flag.Bits.Mode == EN_FIX_RUN_MODE::RUN_SEL_AUTO],
                                    LV_PART_MAIN);
        lv_obj_set_style_text_color(ui_ButtonMoveToScreenProgMain, 
                                    color_text[STC_Ui_Recv.Ctrl.Flag.Bits.Mode == EN_FIX_RUN_MODE::RUN_SEL_PROG],
                                    LV_PART_MAIN);
        lv_obj_set_style_text_color(ui_ButtonMoveToScreenBatMain, 
                                    color_text[STC_Ui_Recv.Ctrl.Flag.Bits.Mode == EN_FIX_RUN_MODE::RUN_SEL_BAT],
                                    LV_PART_MAIN);

        // 업로드 모드 (6, 12, 18)
        lv_obj_set_style_text_color(ui_LabelBatterySelectTarget06AMain, 
                                    color_text[STC_Ui_Recv.Ctrl.Flag.Bits.Sel == EN_SEL_FILE::FILE_SEL_06A],
                                    LV_PART_MAIN);
        lv_obj_set_style_text_color(ui_LabelBatterySelectTarget12AMain, 
                                    color_text[STC_Ui_Recv.Ctrl.Flag.Bits.Sel == EN_SEL_FILE::FILE_SEL_12A],
                                    LV_PART_MAIN);
        lv_obj_set_style_text_color(ui_LabelBatterySelectTarget18AMain, 
                                    color_text[STC_Ui_Recv.Ctrl.Flag.Bits.Sel == EN_SEL_FILE::FILE_SEL_18A],
                                    LV_PART_MAIN);

        // 업로드 파일 명
        lv_label_set_text(ui_LabelBatteryInfoTarget06AMain, strFileInfo_06A.c_str());
        lv_label_set_text(ui_LabelBatteryInfoTarget12AMain, strFileInfo_12A.c_str());
        lv_label_set_text(ui_LabelBatteryInfoTarget18AMain, strFileInfo_18A.c_str());

        // 알람, 볼륨
        if(!m_isDisplayedData[m_CurrentScreen]){
            m_isDisplayedData[m_CurrentScreen] = true;
            lv_dropdown_set_selected(ui_DropdownVolMain, STC_Ui_Recv.Ctrl.Flag.Bits.Vol);
        }
    }
        break;
    case static_cast<uint16_t>(SCREEN_NUMBER::MANUAL):
    {
        STC_UI STC_Ui_Recv = g_controller->GetSTC_Ui_Recv();
        char buf[0x10] = {0};
        String strBatteryLevel = String((uint32_t)m_ArrScaledData[static_cast<uint16_t>(SCALEDDATA::CAPBAT)]) + "%";
        sprintf(buf, "%.1lf", m_ArrScaledData[static_cast<uint16_t>(SCALEDDATA::VOLTBAT)]);
        String strBatteryVolt = String(buf) + "V";
        sprintf(buf, "%.1lf", m_ArrScaledData[static_cast<uint16_t>(SCALEDDATA::TEMPSYS)]);
        String strSysTemp = String(buf) + "°C";
        lv_color_t bg_color_red[2] = {{0x62,0x62,0x62}, {0x00,0x00,0xFF}};
        lv_color_t bg_grad_color_red[2] = {{0x3D,0x3D,0x3D}, {0x00,0x00,0x47}};
        lv_color_t bg_color_green[2] = {{0x62,0x62,0x62}, {0x00,0xFF,0x00}};
        lv_color_t bg_grad_color_green[2] = {{0x3D,0x3D,0x3D}, {0x15,0x3A,0x22}};

        // 배터리 용량
        if(m_ArrScaledData[static_cast<uint16_t>(SCALEDDATA::CAPBAT)] > 60){    
            lv_obj_set_style_bg_color(ui_LabelBatteryLevelManual, lv_color_hex(0x00FF00), LV_PART_MAIN);
            lv_obj_set_style_bg_grad_color(ui_LabelBatteryLevelManual, lv_color_hex(0x223A15), LV_PART_MAIN);
        }else if(m_ArrScaledData[static_cast<uint16_t>(SCALEDDATA::CAPBAT)] > 30){
            lv_obj_set_style_bg_color(ui_LabelBatteryLevelManual, lv_color_hex(0xFF7309), LV_PART_MAIN);
            lv_obj_set_style_bg_grad_color(ui_LabelBatteryLevelManual, lv_color_hex(0x522D00), LV_PART_MAIN);
        }else{
            lv_obj_set_style_bg_color(ui_LabelBatteryLevelManual, lv_color_hex(0xFF0000), LV_PART_MAIN);
            lv_obj_set_style_bg_grad_color(ui_LabelBatteryLevelManual, lv_color_hex(0x470000), LV_PART_MAIN);
        }
        lv_label_set_text(ui_LabelBatteryLevelManual, strBatteryLevel.c_str());

        // 배터리 전압
        if(m_ArrScaledData[static_cast<uint16_t>(SCALEDDATA::VOLTBAT)] < 10.0){
            static bool flicker_batvolt = false;
            lv_color_t color_bg[2] = {{0x00,0x00,0xFF}, {0x00,0xFF,0x00}};
            lv_color_t color_bg_grad[2] = {{0x00,0x00,0x47}, {0x15,0x3A,0x22}};
            lv_obj_set_style_bg_color(ui_LabelBatteryVoltManual, color_bg[flicker_batvolt], LV_PART_MAIN);
            lv_obj_set_style_bg_grad_color(ui_LabelBatteryVoltManual, color_bg_grad[flicker_batvolt], LV_PART_MAIN);
            flicker_batvolt = !flicker_batvolt;
        }else{
            lv_obj_set_style_bg_color(ui_LabelBatteryVoltManual, lv_color_hex(0x00FF00), LV_PART_MAIN);
            lv_obj_set_style_bg_grad_color(ui_LabelBatteryVoltManual, lv_color_hex(0x223A15), LV_PART_MAIN);
        }    
        lv_label_set_text(ui_LabelBatteryVoltManual, strBatteryVolt.c_str());

        // 시스템 온도
        lv_label_set_text(ui_LabelInternalTempManual, strSysTemp.c_str());

        // WiFi Status
        switch(g_custom_wifi->getState_WiFi()){
        case ARDUINO_EVENT_WIFI_STA_CONNECTED:
            lv_image_set_src(ui_ImageWiFiStateManual, &ui_img_77476529);
            break;
        case ARDUINO_EVENT_WIFI_STA_DISCONNECTED:
            lv_image_set_src(ui_ImageWiFiStateManual, &ui_img_99699691);
            break;

        case ARDUINO_EVENT_WIFI_STA_GOT_IP:{
            static const lv_image_dsc_t* arr_img_dsc[5] = {&ui_img_77476529, &ui_img_102207248, &ui_img_950027538, &ui_img_1164275333, &ui_img_915105749};
            lv_image_set_src(ui_ImageWiFiStateManual, arr_img_dsc[g_custom_wifi->GetRSSILevelWiFi()]);
        }   break;
        default: 
            break;
        }

        lv_obj_set_style_bg_color(ui_ButtonACCOFFManual, bg_color_red[STC_Ui_Recv.Ctrl.Manual.Bits.ACC == 0], LV_PART_MAIN);
        lv_obj_set_style_bg_grad_color(ui_ButtonACCOFFManual, bg_grad_color_red[STC_Ui_Recv.Ctrl.Manual.Bits.ACC == 0], LV_PART_MAIN);
        lv_obj_set_style_bg_color(ui_ButtonACCONManual, bg_color_green[STC_Ui_Recv.Ctrl.Manual.Bits.ACC == 1], LV_PART_MAIN);
        lv_obj_set_style_bg_grad_color(ui_ButtonACCONManual, bg_grad_color_green[STC_Ui_Recv.Ctrl.Manual.Bits.ACC == 1], LV_PART_MAIN);

        lv_obj_set_style_bg_color(ui_ButtonVCCOFFManual, bg_color_red[STC_Ui_Recv.Ctrl.Manual.Bits.VCC == 0], LV_PART_MAIN);
        lv_obj_set_style_bg_grad_color(ui_ButtonVCCOFFManual, bg_grad_color_red[STC_Ui_Recv.Ctrl.Manual.Bits.VCC == 0], LV_PART_MAIN);
        lv_obj_set_style_bg_color(ui_ButtonVCCONManual, bg_color_green[STC_Ui_Recv.Ctrl.Manual.Bits.VCC == 1], LV_PART_MAIN);
        lv_obj_set_style_bg_grad_color(ui_ButtonVCCONManual, bg_grad_color_green[STC_Ui_Recv.Ctrl.Manual.Bits.VCC == 1], LV_PART_MAIN);

        lv_obj_set_style_bg_color(ui_ButtonSwitchOFFManual, bg_color_red[STC_Ui_Recv.Ctrl.Manual.Bits.SW == 0], LV_PART_MAIN);
        lv_obj_set_style_bg_grad_color(ui_ButtonSwitchOFFManual, bg_grad_color_red[STC_Ui_Recv.Ctrl.Manual.Bits.SW == 0], LV_PART_MAIN);
        lv_obj_set_style_bg_color(ui_ButtonSwitchLOWManual, bg_color_green[STC_Ui_Recv.Ctrl.Manual.Bits.SW == 1], LV_PART_MAIN);
        lv_obj_set_style_bg_grad_color(ui_ButtonSwitchLOWManual, bg_grad_color_green[STC_Ui_Recv.Ctrl.Manual.Bits.SW == 1], LV_PART_MAIN);
        lv_obj_set_style_bg_color(ui_ButtonSwitchHIGHManual, bg_color_green[STC_Ui_Recv.Ctrl.Manual.Bits.SW == 2], LV_PART_MAIN);
        lv_obj_set_style_bg_grad_color(ui_ButtonSwitchHIGHManual, bg_grad_color_green[STC_Ui_Recv.Ctrl.Manual.Bits.SW == 2], LV_PART_MAIN);

        lv_obj_set_style_bg_color(ui_ButtonLoadOFFManual, bg_color_red[STC_Ui_Recv.Ctrl.Manual.Bits.Load == 0], LV_PART_MAIN);
        lv_obj_set_style_bg_grad_color(ui_ButtonLoadOFFManual, bg_grad_color_red[STC_Ui_Recv.Ctrl.Manual.Bits.Load == 0], LV_PART_MAIN);
        lv_obj_set_style_bg_color(ui_ButtonLoadOUTManual, bg_color_green[STC_Ui_Recv.Ctrl.Manual.Bits.Load == 1], LV_PART_MAIN);
        lv_obj_set_style_bg_grad_color(ui_ButtonLoadOUTManual, bg_grad_color_green[STC_Ui_Recv.Ctrl.Manual.Bits.Load == 1], LV_PART_MAIN);
        lv_obj_set_style_bg_color(ui_ButtonLoadBatManual, bg_color_green[STC_Ui_Recv.Ctrl.Manual.Bits.Load == 2], LV_PART_MAIN);
        lv_obj_set_style_bg_grad_color(ui_ButtonLoadBatManual, bg_grad_color_green[STC_Ui_Recv.Ctrl.Manual.Bits.Load == 2], LV_PART_MAIN);
        lv_obj_set_style_bg_color(ui_ButtonLoadBothManual, bg_color_green[STC_Ui_Recv.Ctrl.Manual.Bits.Load == 3], LV_PART_MAIN);
        lv_obj_set_style_bg_grad_color(ui_ButtonLoadBothManual, bg_grad_color_green[STC_Ui_Recv.Ctrl.Manual.Bits.Load == 3], LV_PART_MAIN);
    }
        break;
    case static_cast<uint16_t>(SCREEN_NUMBER::AUTO):
    {
        STC_UI STC_Ui_Recv = g_controller->GetSTC_Ui_Recv();
        char buf[0x10] = {0};
        String strBatteryLevel = String((uint32_t)m_ArrScaledData[static_cast<uint16_t>(SCALEDDATA::CAPBAT)]) + "%";
        sprintf(buf, "%.1lf", m_ArrScaledData[static_cast<uint16_t>(SCALEDDATA::VOLTBAT)]);
        String strBatteryVolt = String(buf) + "V";
        sprintf(buf, "%.1lf", m_ArrScaledData[static_cast<uint16_t>(SCALEDDATA::TEMPSYS)]);
        String strSysTemp = String(buf) + "°C";
        sprintf(buf, "%d / %d", m_cntProduction_Curr, m_cntProduction_Total);
        String strcntProduction = String(buf);

        // 배터리 용량
        if(m_ArrScaledData[static_cast<uint16_t>(SCALEDDATA::CAPBAT)] > 60){    
            lv_obj_set_style_bg_color(ui_LabelBatteryLevelAuto, lv_color_hex(0x00FF00), LV_PART_MAIN);
            lv_obj_set_style_bg_grad_color(ui_LabelBatteryLevelAuto, lv_color_hex(0x223A15), LV_PART_MAIN);
        }else if(m_ArrScaledData[static_cast<uint16_t>(SCALEDDATA::CAPBAT)] > 30){
            lv_obj_set_style_bg_color(ui_LabelBatteryLevelAuto, lv_color_hex(0xFF7309), LV_PART_MAIN);
            lv_obj_set_style_bg_grad_color(ui_LabelBatteryLevelAuto, lv_color_hex(0x522D00), LV_PART_MAIN);
        }else{
            lv_obj_set_style_bg_color(ui_LabelBatteryLevelAuto, lv_color_hex(0xFF0000), LV_PART_MAIN);
            lv_obj_set_style_bg_grad_color(ui_LabelBatteryLevelAuto, lv_color_hex(0x470000), LV_PART_MAIN);
        }
        lv_label_set_text(ui_LabelBatteryLevelAuto, strBatteryLevel.c_str());

        // 배터리 전압
        if(m_ArrScaledData[static_cast<uint16_t>(SCALEDDATA::VOLTBAT)] < 10.0){
            static bool flicker_batvolt = false;
            lv_color_t color_bg[2] = {{0x00,0x00,0xFF}, {0x00,0xFF,0x00}};
            lv_color_t color_bg_grad[2] = {{0x00,0x00,0x47}, {0x15,0x3A,0x22}};
            lv_obj_set_style_bg_color(ui_LabelBatteryVoltAuto, color_bg[flicker_batvolt], LV_PART_MAIN);
            lv_obj_set_style_bg_grad_color(ui_LabelBatteryVoltAuto, color_bg_grad[flicker_batvolt], LV_PART_MAIN);
            flicker_batvolt = !flicker_batvolt;
        }else{
            lv_obj_set_style_bg_color(ui_LabelBatteryVoltAuto, lv_color_hex(0x00FF00), LV_PART_MAIN);
            lv_obj_set_style_bg_grad_color(ui_LabelBatteryVoltAuto, lv_color_hex(0x223A15), LV_PART_MAIN);
        }    
        lv_label_set_text(ui_LabelBatteryVoltAuto, strBatteryVolt.c_str());

        // 시스템 온도
        lv_label_set_text(ui_LabelInternalTempAuto, strSysTemp.c_str());

        // 양산 개수
        lv_label_set_text(ui_LabelBatteryProductionQuantityAuto, strcntProduction.c_str());

        // WiFi Status
        switch(g_custom_wifi->getState_WiFi()){
        case ARDUINO_EVENT_WIFI_STA_CONNECTED:
            lv_image_set_src(ui_ImageWiFiStateAuto, &ui_img_77476529);
            break;
        case ARDUINO_EVENT_WIFI_STA_DISCONNECTED:
            lv_image_set_src(ui_ImageWiFiStateAuto, &ui_img_99699691);
            break;

        case ARDUINO_EVENT_WIFI_STA_GOT_IP:{
            static const lv_image_dsc_t* arr_img_dsc[5] = {&ui_img_77476529, &ui_img_102207248, &ui_img_950027538, &ui_img_1164275333, &ui_img_915105749};
            lv_image_set_src(ui_ImageWiFiStateAuto, arr_img_dsc[g_custom_wifi->GetRSSILevelWiFi()]);
        }   break;
        default: 
            break;
        }
 
        if(!m_isDisplayedData[m_CurrentScreen]){
            m_isDisplayedData[m_CurrentScreen] = true;
            if(STC_Ui_Recv.Ctrl.Auto.Bits.Prog) lv_obj_add_state(ui_CheckboxProgAuto, LV_STATE_CHECKED);
            else lv_obj_clear_state(ui_CheckboxProgAuto, LV_STATE_CHECKED);
            if(STC_Ui_Recv.Ctrl.Auto.Bits.LED) lv_obj_add_state(ui_CheckboxLEDAuto, LV_STATE_CHECKED);
            else lv_obj_clear_state(ui_CheckboxLEDAuto, LV_STATE_CHECKED);
            if(STC_Ui_Recv.Ctrl.Auto.Bits.AlarmLED) lv_obj_add_state(ui_CheckboxLEDAlarmAuto, LV_STATE_CHECKED);
            else lv_obj_clear_state(ui_CheckboxLEDAlarmAuto, LV_STATE_CHECKED);
            if(STC_Ui_Recv.Ctrl.Auto.Bits.CurrLow) lv_obj_add_state(ui_CheckboxCurrentLowAuto, LV_STATE_CHECKED);
            else lv_obj_clear_state(ui_CheckboxCurrentLowAuto, LV_STATE_CHECKED);
            if(STC_Ui_Recv.Ctrl.Auto.Bits.CurrHigh) lv_obj_add_state(ui_CheckboxCurrentHighAuto, LV_STATE_CHECKED);
            else lv_obj_clear_state(ui_CheckboxCurrentHighAuto, LV_STATE_CHECKED);
            if(STC_Ui_Recv.Ctrl.Auto.Bits.DisCharge) lv_obj_add_state(ui_CheckboxDischargeAuto, LV_STATE_CHECKED);
            else lv_obj_clear_state(ui_CheckboxDischargeAuto, LV_STATE_CHECKED);
            if(STC_Ui_Recv.Ctrl.Auto.Bits.Log) lv_obj_add_state(ui_CheckboxLogAuto, LV_STATE_CHECKED);
            else lv_obj_clear_state(ui_CheckboxLogAuto, LV_STATE_CHECKED);
        }
    }
        break;
    case static_cast<uint16_t>(SCREEN_NUMBER::PROG):
    {
        STC_UI STC_Ui_Recv = g_controller->GetSTC_Ui_Recv();
        char buf[0x10] = {0};
        String strBatteryLevel = String((uint32_t)m_ArrScaledData[static_cast<uint16_t>(SCALEDDATA::CAPBAT)]) + "%";
        sprintf(buf, "%.1lf", m_ArrScaledData[static_cast<uint16_t>(SCALEDDATA::VOLTBAT)]);
        String strBatteryVolt = String(buf) + "V";
        sprintf(buf, "%.1lf", m_ArrScaledData[static_cast<uint16_t>(SCALEDDATA::TEMPSYS)]);
        String strSysTemp = String(buf) + "°C";
        sprintf(buf, "%d / %d", m_cntProduction_Curr, m_cntProduction_Total);
        String strcntProduction = String(buf);

        // 배터리 용량
        if(m_ArrScaledData[static_cast<uint16_t>(SCALEDDATA::CAPBAT)] > 60){    
            lv_obj_set_style_bg_color(ui_LabelBatteryLevelProg, lv_color_hex(0x00FF00), LV_PART_MAIN);
            lv_obj_set_style_bg_grad_color(ui_LabelBatteryLevelProg, lv_color_hex(0x223A15), LV_PART_MAIN);
        }else if(m_ArrScaledData[static_cast<uint16_t>(SCALEDDATA::CAPBAT)] > 30){
            lv_obj_set_style_bg_color(ui_LabelBatteryLevelProg, lv_color_hex(0xFF7309), LV_PART_MAIN);
            lv_obj_set_style_bg_grad_color(ui_LabelBatteryLevelProg, lv_color_hex(0x522D00), LV_PART_MAIN);
        }else{
            lv_obj_set_style_bg_color(ui_LabelBatteryLevelProg, lv_color_hex(0xFF0000), LV_PART_MAIN);
            lv_obj_set_style_bg_grad_color(ui_LabelBatteryLevelProg, lv_color_hex(0x470000), LV_PART_MAIN);
        }
        lv_label_set_text(ui_LabelBatteryLevelProg, strBatteryLevel.c_str());

        // 배터리 전압
        if(m_ArrScaledData[static_cast<uint16_t>(SCALEDDATA::VOLTBAT)] < 10.0){
            static bool flicker_batvolt = false;
            lv_color_t color_bg[2] = {{0x00,0x00,0xFF}, {0x00,0xFF,0x00}};
            lv_color_t color_bg_grad[2] = {{0x00,0x00,0x47}, {0x15,0x3A,0x22}};
            lv_obj_set_style_bg_color(ui_LabelBatteryVoltProg, color_bg[flicker_batvolt], LV_PART_MAIN);
            lv_obj_set_style_bg_grad_color(ui_LabelBatteryVoltProg, color_bg_grad[flicker_batvolt], LV_PART_MAIN);
            flicker_batvolt = !flicker_batvolt;
        }else{
            lv_obj_set_style_bg_color(ui_LabelBatteryVoltProg, lv_color_hex(0x00FF00), LV_PART_MAIN);
            lv_obj_set_style_bg_grad_color(ui_LabelBatteryVoltProg, lv_color_hex(0x223A15), LV_PART_MAIN);
        }    
        lv_label_set_text(ui_LabelBatteryVoltProg, strBatteryVolt.c_str());

        // 시스템 온도
        lv_label_set_text(ui_LabelInternalTempProg, strSysTemp.c_str());

        // 양산 개수
        lv_label_set_text(ui_LabelBatteryProductionQuantityProg, strcntProduction.c_str());

        // WiFi Status
        switch(g_custom_wifi->getState_WiFi()){
        case ARDUINO_EVENT_WIFI_STA_CONNECTED:
            lv_image_set_src(ui_ImageWiFiStateProg, &ui_img_77476529);
            break;
        case ARDUINO_EVENT_WIFI_STA_DISCONNECTED:
            lv_image_set_src(ui_ImageWiFiStateProg, &ui_img_99699691);
            break;

        case ARDUINO_EVENT_WIFI_STA_GOT_IP:{
            static const lv_image_dsc_t* arr_img_dsc[5] = {&ui_img_77476529, &ui_img_102207248, &ui_img_950027538, &ui_img_1164275333, &ui_img_915105749};
            lv_image_set_src(ui_ImageWiFiStateProg, arr_img_dsc[g_custom_wifi->GetRSSILevelWiFi()]);
        }   break;
        default: 
            break;
        }

        if(!m_isDisplayedData[m_CurrentScreen]){
            m_isDisplayedData[m_CurrentScreen] = true;
            lv_color_t bg_color_red[2] = {{0x62,0x62,0x62}, {0x00,0x00,0xFF}};
            lv_color_t bg_grad_color_red[2] = {{0x3D,0x3D,0x3D}, {0x00,0x00,0x47}};
            lv_color_t bg_color_green[2] = {{0x62,0x62,0x62}, {0x00,0xFF,0x00}};
            lv_color_t bg_grad_color_green[2] = {{0x3D,0x3D,0x3D}, {0x15,0x3A,0x22}};

            lv_obj_set_style_bg_color(ui_ButtonMoodSaveProg, bg_color_green[STC_Ui_Recv.Ctrl.Prog.Bits.Mood == 0], LV_PART_MAIN);
            lv_obj_set_style_bg_grad_color(ui_ButtonMoodSaveProg, bg_grad_color_green[STC_Ui_Recv.Ctrl.Prog.Bits.Mood == 0], LV_PART_MAIN);
            lv_obj_set_style_bg_color(ui_ButtonMoodONProg, bg_color_green[STC_Ui_Recv.Ctrl.Prog.Bits.Mood == 1], LV_PART_MAIN);
            lv_obj_set_style_bg_grad_color(ui_ButtonMoodONProg, bg_grad_color_green[STC_Ui_Recv.Ctrl.Prog.Bits.Mood == 1], LV_PART_MAIN);
            lv_obj_set_style_bg_color(ui_ButtonMoodOFFProg, bg_color_red[STC_Ui_Recv.Ctrl.Prog.Bits.Mood == 2], LV_PART_MAIN);
            lv_obj_set_style_bg_grad_color(ui_ButtonMoodOFFProg, bg_grad_color_red[STC_Ui_Recv.Ctrl.Prog.Bits.Mood == 2], LV_PART_MAIN);

            lv_obj_set_style_bg_color(ui_ButtonShareOFFProg, bg_color_red[STC_Ui_Recv.Ctrl.Prog.Bits.Share == 0], LV_PART_MAIN);
            lv_obj_set_style_bg_grad_color(ui_ButtonShareOFFProg, bg_grad_color_red[STC_Ui_Recv.Ctrl.Prog.Bits.Share == 0], LV_PART_MAIN);
            lv_obj_set_style_bg_color(ui_ButtonShare12D5VProg, bg_color_green[STC_Ui_Recv.Ctrl.Prog.Bits.Share == 1], LV_PART_MAIN);
            lv_obj_set_style_bg_grad_color(ui_ButtonShare12D5VProg, bg_grad_color_green[STC_Ui_Recv.Ctrl.Prog.Bits.Share == 1], LV_PART_MAIN);
            lv_obj_set_style_bg_color(ui_ButtonShare12D3VProg, bg_color_green[STC_Ui_Recv.Ctrl.Prog.Bits.Share == 2], LV_PART_MAIN);
            lv_obj_set_style_bg_grad_color(ui_ButtonShare12D3VProg, bg_grad_color_green[STC_Ui_Recv.Ctrl.Prog.Bits.Share == 2], LV_PART_MAIN);

            lv_obj_set_style_bg_color(ui_ButtonUnitWATTProg, bg_color_green[STC_Ui_Recv.Ctrl.Prog.Bits.Unit == 1], LV_PART_MAIN);
            lv_obj_set_style_bg_grad_color(ui_ButtonUnitWATTProg, bg_grad_color_green[STC_Ui_Recv.Ctrl.Prog.Bits.Unit == 1], LV_PART_MAIN);
            lv_obj_set_style_bg_color(ui_ButtonUnitAMPProg, bg_color_green[STC_Ui_Recv.Ctrl.Prog.Bits.Unit == 0], LV_PART_MAIN);
            lv_obj_set_style_bg_grad_color(ui_ButtonUnitAMPProg, bg_grad_color_green[STC_Ui_Recv.Ctrl.Prog.Bits.Unit == 0], LV_PART_MAIN);
        }
    }
        break;
    case static_cast<uint16_t>(SCREEN_NUMBER::BAT):
    {
        STC_UI STC_Ui_Recv = g_controller->GetSTC_Ui_Recv();
        char buf[0x10] = {0};
        String strBatteryLevel = String((uint32_t)m_ArrScaledData[static_cast<uint16_t>(SCALEDDATA::CAPBAT)]) + "%";
        sprintf(buf, "%.1lf", m_ArrScaledData[static_cast<uint16_t>(SCALEDDATA::VOLTBAT)]);
        String strBatteryVolt = String(buf) + "V";
        sprintf(buf, "%.1lf", m_ArrScaledData[static_cast<uint16_t>(SCALEDDATA::TEMPSYS)]);
        String strSysTemp = String(buf) + "°C";

        // 배터리 용량
        if(m_ArrScaledData[static_cast<uint16_t>(SCALEDDATA::CAPBAT)] > 60){    
            lv_obj_set_style_bg_color(ui_LabelBatteryLevelBat, lv_color_hex(0x00FF00), LV_PART_MAIN);
            lv_obj_set_style_bg_grad_color(ui_LabelBatteryLevelBat, lv_color_hex(0x223A15), LV_PART_MAIN);
        }else if(m_ArrScaledData[static_cast<uint16_t>(SCALEDDATA::CAPBAT)] > 30){
            lv_obj_set_style_bg_color(ui_LabelBatteryLevelBat, lv_color_hex(0xFF7309), LV_PART_MAIN);
            lv_obj_set_style_bg_grad_color(ui_LabelBatteryLevelBat, lv_color_hex(0x522D00), LV_PART_MAIN);
        }else{
            lv_obj_set_style_bg_color(ui_LabelBatteryLevelBat, lv_color_hex(0xFF0000), LV_PART_MAIN);
            lv_obj_set_style_bg_grad_color(ui_LabelBatteryLevelBat, lv_color_hex(0x470000), LV_PART_MAIN);
        }
        lv_label_set_text(ui_LabelBatteryLevelBat, strBatteryLevel.c_str());

        // 배터리 전압
        if(m_ArrScaledData[static_cast<uint16_t>(SCALEDDATA::VOLTBAT)] < 10.0){
            static bool flicker_batvolt = false;
            lv_color_t color_bg[2] = {{0x00,0x00,0xFF}, {0x00,0xFF,0x00}};
            lv_color_t color_bg_grad[2] = {{0x00,0x00,0x47}, {0x15,0x3A,0x22}};
            lv_obj_set_style_bg_color(ui_LabelBatteryVoltBat, color_bg[flicker_batvolt], LV_PART_MAIN);
            lv_obj_set_style_bg_grad_color(ui_LabelBatteryVoltBat, color_bg_grad[flicker_batvolt], LV_PART_MAIN);
            flicker_batvolt = !flicker_batvolt;
        }else{
            lv_obj_set_style_bg_color(ui_LabelBatteryVoltBat, lv_color_hex(0x00FF00), LV_PART_MAIN);
            lv_obj_set_style_bg_grad_color(ui_LabelBatteryVoltBat, lv_color_hex(0x223A15), LV_PART_MAIN);
        }    
        lv_label_set_text(ui_LabelBatteryVoltBat, strBatteryVolt.c_str());

        // 시스템 온도
        lv_label_set_text(ui_LabelInternalTempBat, strSysTemp.c_str());

        // WiFi Status
        switch(g_custom_wifi->getState_WiFi()){
        case ARDUINO_EVENT_WIFI_STA_CONNECTED:
            lv_image_set_src(ui_ImageWiFiStateBat, &ui_img_77476529);
            break;
        case ARDUINO_EVENT_WIFI_STA_DISCONNECTED:
            lv_image_set_src(ui_ImageWiFiStateBat, &ui_img_99699691);
            break;

        case ARDUINO_EVENT_WIFI_STA_GOT_IP:{
            static const lv_image_dsc_t* arr_img_dsc[5] = {&ui_img_77476529, &ui_img_102207248, &ui_img_950027538, &ui_img_1164275333, &ui_img_915105749};
            lv_image_set_src(ui_ImageWiFiStateBat, arr_img_dsc[g_custom_wifi->GetRSSILevelWiFi()]);
        }   break;
        default: 
            break;
        }

        if(!m_isDisplayedData[m_CurrentScreen]){
            m_isDisplayedData[m_CurrentScreen] = true;
            if(STC_Ui_Recv.Ctrl.Bat.Bits.Log) lv_obj_add_state(ui_CheckboxSaveLogBat, LV_STATE_CHECKED);
            else lv_obj_clear_state(ui_CheckboxSaveLogBat, LV_STATE_CHECKED);

            lv_dropdown_set_selected(ui_DropdownFirstBat, STC_Ui_Recv.Ctrl.Bat.Bits.First);
            lv_dropdown_set_selected(ui_DropdownEndBat, STC_Ui_Recv.Ctrl.Bat.Bits.End);
            lv_dropdown_set_selected(ui_DropdownCycleBat, STC_Ui_Recv.Ctrl.Bat.Bits.Cycle);
        }
    }
        break;
    case static_cast<uint16_t>(SCREEN_NUMBER::PROGRESS):
    {
        STC_UI STC_Ui_Recv = g_controller->GetSTC_Ui_Recv();
        uint8_t state = STC_Ui_Recv.Status.State;
        String strState = String(state);
        lv_label_set_text(ui_LabelStateLog, strState.c_str());
        lv_bar_set_value(ui_BarProgressLog, STC_Ui_Recv.Status.Progress, LV_ANIM_OFF);

        // WiFi Status
        switch(g_custom_wifi->getState_WiFi()){
        case ARDUINO_EVENT_WIFI_STA_CONNECTED:
            lv_image_set_src(ui_ImageWiFiStateLog, &ui_img_77476529);
            break;
        case ARDUINO_EVENT_WIFI_STA_DISCONNECTED:
            lv_image_set_src(ui_ImageWiFiStateLog, &ui_img_99699691);
            break;

        case ARDUINO_EVENT_WIFI_STA_GOT_IP:{
            static const lv_image_dsc_t* arr_img_dsc[5] = {&ui_img_77476529, &ui_img_102207248, &ui_img_950027538, &ui_img_1164275333, &ui_img_915105749};
            lv_image_set_src(ui_ImageWiFiStateLog, arr_img_dsc[g_custom_wifi->GetRSSILevelWiFi()]);
        }   break;
        default: 
            break;
        }
    }
        break;
    case static_cast<uint16_t>(SCREEN_NUMBER::CONFIG):
    {
        
    }
        break;
    default:
        break;
    }

    m_isDisplayedData[m_CurrentScreen] = true;
}

void Custom_UI::LoadConfigData()
{
    String strBuf;
    char cBuf[256] = {0};
    lv_textarea_set_text(ui_TextAreaWiFiSSIDConfig, g_config_load.wifi.ssid);
    lv_textarea_set_text(ui_TextAreaWiFiPwdConfig, g_config_load.wifi.pwd);

    sprintf(cBuf, "%d.%d.%d.%d",
            g_config_load.wifi.ServerIP[0],
            g_config_load.wifi.ServerIP[1],
            g_config_load.wifi.ServerIP[2],
            g_config_load.wifi.ServerIP[3]);
    lv_textarea_set_text(ui_TextAreaHostIPConfig, cBuf);
}

void Custom_UI::SaveConfigData()
{
    lv_timer_pause(g_reft_timer);
    String strBuf;
    // WiFi
    const char *wifissid = lv_textarea_get_text(ui_TextAreaWiFiSSIDConfig);
    const char *wifipwd = lv_textarea_get_text(ui_TextAreaWiFiPwdConfig);
    const char *wifihostip = lv_textarea_get_text(ui_TextAreaHostIPConfig);
    char copy_wifihostip[16] = {0};

    memcpy(copy_wifihostip, wifihostip, strlen(wifihostip));
    memcpy(g_config_save.wifi.ssid, wifissid, strlen(wifissid));
    memcpy(g_config_save.wifi.pwd, wifipwd, strlen(wifipwd));

    char *token = strtok(copy_wifihostip, ".");
    int idx = 0;
    while (token != NULL && idx < 4) {
        g_config_save.wifi.ServerIP[idx++] = atoi(token);
        token = strtok(NULL, ".");
    }

    if(WriteConfigToFlash()){
        memcpy(&g_config_load, &g_config_save, sizeof(STC_CONFIG));
        lv_timer_resume(g_reft_timer);
        show_toast("Success to save.\nRestart to apply.", 3000);
    }
}

void Custom_UI::ProcLogData(uint8_t cmd)
{   
    // ===== static 상태 (초기화 + 런타임 유지) =====
    #define MAX_LINES      100
    #define LINE_BUF_SIZE  512

    static bool init_done = false;
    static lv_obj_t* log_labels[MAX_LINES];
    static int line_height = 0;
    static char line_acc[LINE_BUF_SIZE];
    static int  line_len = 0;
    static int  line_count = 0;

    lv_obj_t* container = ui_ContainerTextAreaLog;

    switch(cmd){
    case 0:{
        // ===== 1. 초기화 (1회만) =====
        if(!init_done)
        {
            const lv_font_t* font = &ui_font_D2Coding_16;

            //lv_obj_set_flex_flow(container, LV_FLEX_FLOW_COLUMN);
            //lv_obj_set_scroll_dir(container, LV_DIR_VER);
            lv_obj_set_style_width(container, 6, LV_PART_SCROLLBAR);
            lv_obj_set_style_bg_color(container, lv_color_t({255, 255, 255}), LV_PART_SCROLLBAR);
            lv_obj_set_style_bg_opa(container, LV_OPA_COVER, LV_PART_SCROLLBAR);
            line_height = lv_font_get_line_height(font);

            for(int i = 0; i < MAX_LINES; i++)
            {
                log_labels[i] = lv_label_create(container);
                //lv_obj_set_align(log_labels[i], LV_ALIGN_TOP_LEFT);
                lv_obj_set_size(log_labels[i], lv_pct(100), line_height);
                lv_obj_set_style_text_color(log_labels[i], lv_color_white(), 0);
                lv_obj_set_style_text_font(log_labels[i], font, 0);
                lv_label_set_long_mode(log_labels[i], LV_LABEL_LONG_CLIP);
                lv_label_set_text(log_labels[i], "");
            }

            init_done = true;
        }
    }   break;
    case 1:{
        for(int i = 0; i < MAX_LINES; i++)
        {
            if(!log_labels[i]) continue;
            lv_label_set_text(log_labels[i], "");
        }
        line_count = 0;
        line_len = 0;
    }   break;
    case 2:{
        // ===== 2. Queue 읽기 =====
        Queue* queue_Log = g_controller->GetQueueLog();
        int buf_len = (int)queue_Log->GetDataLength();

        if(!buf_len) return;

        int idx = queue_Log->GetTail();
        bool isCarrigeReturn = false;

        // ===== 3. 스트림 처리 =====
        for(int i = 0; i < buf_len; i++)
        {
            char c = queue_Log->GetData(idx++);
            idx &= (MAXBUFSIZE - 1);

            // overflow 방지
            if(line_len >= LINE_BUF_SIZE - 1)
            {
                line_len = 0;
            }

            // 문자 누적
            line_acc[line_len++] = c;
            line_acc[line_len] = '\0';

            // ===== "\r\n" 감지 =====
            if(line_len >= 2 &&
            line_acc[line_len - 2] == '\r' &&
            line_acc[line_len - 1] == '\n')
            {
                // "\r\n" 제거
                line_acc[line_len - 2] = '\0';
                isCarrigeReturn = true;

                // 다음 라인 준비
                line_len = 0;              
            }
        }

        if(isCarrigeReturn){
            // ===== 현재 라벨에 실시간 표시 후 다음 라인으로 이동 =====
            if(line_count < MAX_LINES - 1)
            {
                lv_label_set_text(log_labels[line_count++], line_acc);
            }
            else
            {
                lv_label_set_text(log_labels[MAX_LINES - 1], line_acc);

                // ===== shift =====
                for(int j = 0; j < MAX_LINES - 1; j++)
                {
                    const char* next = lv_label_get_text(log_labels[j + 1]);
                    lv_label_set_text(log_labels[j], next);
                }

                // 마지막 라벨 초기화
                lv_label_set_text(log_labels[MAX_LINES - 1], "");
            }
        }else{
            // ===== 현재 라벨에 실시간 표시 =====
            lv_label_set_text(log_labels[line_count], line_acc);
        }

        queue_Log->Delete(buf_len);

        // =========================
        // 4. AUTO FOLLOW (핵심)
        // =========================
        if(m_log_auto_follow && m_log_user_scrolled == false)
        {
            lv_obj_scroll_to_view(log_labels[line_count], LV_ANIM_OFF);
        }

        // 복구 체크 (중요)
        lv_coord_t scroll_y = lv_obj_get_scroll_y(container);
        lv_coord_t cont_h   = lv_obj_get_height(container);
        lv_coord_t last_y   = lv_obj_get_y(log_labels[line_count]);

        if(last_y <= scroll_y + cont_h + 5)
        {
            m_log_user_scrolled = false;
            m_log_auto_follow = true;
        }
    }   break;
    default :
        break;
    }
}

bool Custom_UI::enqueue_anim_obj(lv_obj_t* scr, lv_scr_load_anim_t anim, uint32_t time, uint32_t delay)
{
    int next = (m_tail_anim_queue + 1) % 10;

    if (next == m_head_anim_queue)
        return false; // full

    m_anim_queue[m_tail_anim_queue] = {scr, anim, time, delay};
    m_tail_anim_queue = next;

    return true;
}

bool Custom_UI::enqueue_anim_enum(EN_LCD_PAGE scr, lv_scr_load_anim_t anim, uint32_t time, uint32_t delay)
{
    lv_obj_t* screens[EN_LCD_PAGE::LCD_PAGE_LEN] ={ ui_ScreenMain, ui_ScreenManual, ui_ScreenAuto, ui_ScreenProg, ui_ScreenBat, ui_ScreenLog};

    int next = (m_tail_anim_queue + 1) % 10;

    if (next == m_head_anim_queue)
        return false; // full

    m_anim_queue[m_tail_anim_queue] = {screens[scr], anim, time, delay};
    m_tail_anim_queue = next;

    return true;
}

bool Custom_UI::dequeue_anim(ScreenAnimReq* out)
{
    if (m_head_anim_queue == m_tail_anim_queue)
        return false;

    *out = m_anim_queue[m_head_anim_queue];
    m_head_anim_queue = (m_head_anim_queue + 1) % 10;

    return true;
}

void Custom_UI::process_anim_queue()
{
    if (m_anim_running)
        return;

    ScreenAnimReq req;

    if (!dequeue_anim(&req))
        return;

    m_anim_running = true;

    lv_screen_load_anim(req.screen,
                        req.anim_type,
                        req.time,
                        req.delay,
                        false);

    m_anim_end_time = lv_tick_get() + req.time + req.delay;
}

void Custom_UI::update_anim_state()
{
    if (m_anim_running && lv_tick_get() >= m_anim_end_time && lv_anim_count_running() == 0)
    {
        m_anim_running = false;
    }
}

uint8_t Custom_UI::GetCurrentScreen()
{
    return m_CurrentScreen;
}

uint8_t Custom_UI::GetLCDDuty()
{
    return m_LCD_Duty;
}

bool Custom_UI::GetDebugStatus()
{
    return m_Debug_Status;
}

void Custom_UI::SetCUICmd_MainLoop(uint16_t cmd)
{
    m_CUICmd_MainLoop = cmd;
}

void Custom_UI::SetCurrentScreen(uint8_t num)
{
    m_CurrentScreen = num;
}

void Custom_UI::SetBeforeScreen(uint8_t num)
{
    m_BeforeScreen = num;
}

void Custom_UI::SetLCDDuty(uint8_t val)
{
    m_LCD_Duty = val;
}

void Custom_UI::SetDebugStatus(bool stat)
{
    m_Debug_Status = stat;
}

void Custom_UI::SetLogAutoFollow(bool stat)
{
    m_log_auto_follow = stat;
}

void Custom_UI::SetLogUserScrolled(bool stat)
{
    m_log_user_scrolled = stat;
}

void Custom_UI::SetOptionsWiFiID(String str)
{
    m_strOptions_WiFiID = str;
}

void Custom_UI::SetOptionsHostIP(String str)
{
    m_strOptions_HostIP = str;
}

void Custom_UI::SetRecvData(String str)
{
    m_strRecvData = str;
}

void Custom_UI::SetcntProduction_Curr(uint16_t val)
{
    m_cntProduction_Curr = val;
}

void Custom_UI::SetcntProduction_Total(uint16_t val)
{
    m_cntProduction_Total = val;
}

void Custom_UI::SetupdateProgress(uint8_t val)
{
    m_updateProgress = val;
}

void Custom_UI::SetisDisplayedData(uint32_t screen, bool state)
{
    m_isDisplayedData[screen] = state;
}

// ui_events.c override
void onChangedScreenToConfig(lv_event_t * e)
{
	// Your code here
    g_custom_ui->SetisDisplayedData(static_cast<uint16_t>(SCREEN_NUMBER::CONFIG), false);
    g_custom_ui->SetCurrentScreen(static_cast<uint16_t>(SCREEN_NUMBER::CONFIG));
    g_custom_ui->SendCmdToQueue(static_cast<uint16_t>(Custom_UI::CUI_CMD::CUI_CMD_LOAD_CONFIG));
}

void onClickedButtonMoveToScreenManualMain(lv_event_t * e)
{
	// Your code here
    g_custom_ui->SetisDisplayedData(static_cast<uint16_t>(SCREEN_NUMBER::MANUAL), false);
    g_custom_ui->SetCurrentScreen(static_cast<uint16_t>(SCREEN_NUMBER::MANUAL));
    g_controller->onClickedButtonMoveToScreenManual();
}

void onClickedButtonMoveToScreenAutoMain(lv_event_t * e)
{
	// Your code here
    g_controller->onClickedButtonMoveToScreenAuto();
}

void onLongPressedButtonMoveToScreenAutoMain(lv_event_t * e)
{
    g_custom_ui->SetisDisplayedData(static_cast<uint16_t>(SCREEN_NUMBER::AUTO), false);
    g_custom_ui->SetCurrentScreen(static_cast<uint16_t>(SCREEN_NUMBER::AUTO));
    g_controller->onLongPressedButtonMoveToScreenAuto();
}

void onClickedButtonMoveToScreenProgMain(lv_event_t * e)
{
	// Your code here
    g_controller->onClickedButtonMoveToScreenProg();
}

void onLongPressedButtonMoveToScreenProgMain(lv_event_t * e)
{
    g_custom_ui->SetisDisplayedData(static_cast<uint16_t>(SCREEN_NUMBER::PROG), false);
    g_custom_ui->SetCurrentScreen(static_cast<uint16_t>(SCREEN_NUMBER::PROG));
    g_controller->onLongPressedButtonMoveToScreenProg();
}

void onClickedButtonMoveToScreenBatMain(lv_event_t * e)
{
	// Your code here
    g_controller->onClickedButtonMoveToScreenBat();
}

void onLongPressedButtonMoveToScreenBatMain(lv_event_t * e)
{
    g_custom_ui->SetisDisplayedData(static_cast<uint16_t>(SCREEN_NUMBER::BAT), false);
    g_custom_ui->SetCurrentScreen(static_cast<uint16_t>(SCREEN_NUMBER::BAT));
    g_controller->onLongPressedButtonMoveToScreenBat();
}

void onClickedLabelBatterySelectTarget06AMain(lv_event_t * e)
{
	// Your code here
	g_controller->onClickedLabelBatterySelectTarget06AMain();
}

void onClickedLabelBatterySelectTarget12AMain(lv_event_t * e)
{
	// Your code here
    g_controller->onClickedLabelBatterySelectTarget12AMain();
}

void onClickedLabelBatterySelectTarget18AMain(lv_event_t * e)
{
	// Your code here
    g_controller->onClickedLabelBatterySelectTarget18AMain();
}

void onValueChangedDropdownVolMain(lv_event_t * e)
{
    // Your code here
    uint8_t idx = lv_dropdown_get_selected(ui_DropdownVolMain);
    g_controller->onValueChangedDropdownVolMain(idx);
}

void onChangedScreenToMain(lv_event_t * e)
{
	// Your code here
    g_custom_ui->SetisDisplayedData(static_cast<uint16_t>(SCREEN_NUMBER::MAIN), false);
    g_custom_ui->SetCurrentScreen(static_cast<uint16_t>(SCREEN_NUMBER::MAIN));
}

void onClickedButtonRetrieveConfig(lv_event_t * e)
{
	// Your code here
    g_custom_ui->SendCmdToQueue(static_cast<uint16_t>(Custom_UI::CUI_CMD::CUI_CMD_LOAD_CONFIG));
}

void onClickedButtonSaveConfig(lv_event_t * e)
{
	// Your code here
    g_custom_ui->SendCmdToQueue(static_cast<uint16_t>(Custom_UI::CUI_CMD::CUI_CMD_SAVE_CONFIG));
}

void onPressedContainerTextAreaLog(lv_event_t * e)
{
    g_custom_ui->SetLogUserScrolled(true);
    g_custom_ui->SetLogAutoFollow(false);
}

void onClickedButtonMoveToSceenMainManual(lv_event_t * e)
{
    g_custom_ui->SetisDisplayedData(static_cast<uint16_t>(SCREEN_NUMBER::MAIN), false);
    g_custom_ui->SetCurrentScreen(static_cast<uint16_t>(SCREEN_NUMBER::MAIN));
    g_controller->onClickedButtonMoveToSceenMainManual();
}

void onClickedButtonACCOFFManual(lv_event_t * e)
{
	// Your code here
    g_controller->onClickedButtonACCOFFManual();
}

void onClickedButtonACCONManual(lv_event_t * e)
{
	// Your code here
    g_controller->onClickedButtonACCONManual();
}

void onClickedButtonVCCOFFManual(lv_event_t * e)
{
	// Your code here
    g_controller->onClickedButtonVCCOFFManual();
}

void onClickedButtonVCCONManual(lv_event_t * e)
{
	// Your code here
    g_controller->onClickedButtonVCCONManual();
}

void onClickedButtonSwitchOFFManual(lv_event_t * e)
{
	// Your code here
    g_controller->onClickedButtonSwitchOFFManual();
}

void onClickedButtonSwitchLOWManual(lv_event_t * e)
{
	// Your code here
    g_controller->onClickedButtonSwitchLOWManual();
}

void onClickedButtonSwitchHIGHManual(lv_event_t * e)
{
	// Your code here
    g_controller->onClickedButtonSwitchHIGHManual();
}

void onClickedButtonLoadOFFManual(lv_event_t * e)
{
	// Your code here
    g_controller->onClickedButtonLoadOFFManual();
}

void onClickedButtonLoadOUTManual(lv_event_t * e)
{
	// Your code here
    g_controller->onClickedButtonLoadOUTManual();
}

void onClickedButtonLoadBatManual(lv_event_t * e)
{
	// Your code here
    g_controller->onClickedButtonLoadBatManual();
}

void onClickedButtonLoadBothManual(lv_event_t * e)
{
	// Your code here
    g_controller->onClickedButtonLoadBothManual();
}

void onClickedButtonMoveToSceenMainAuto(lv_event_t * e)
{
    g_custom_ui->SetisDisplayedData(static_cast<uint16_t>(SCREEN_NUMBER::MAIN), false);
    g_custom_ui->SetCurrentScreen(static_cast<uint16_t>(SCREEN_NUMBER::MAIN));
    g_controller->onClickedButtonMoveToSceenMainAuto();
}

void onCheckedProgAuto(lv_event_t * e)
{
	// Your code here
}

void onUncheckedProgAuto(lv_event_t * e)
{
	// Your code here
}

void onCheckedLEDAuto(lv_event_t * e)
{
	// Your code here
}

void onUncheckedLEDAuto(lv_event_t * e)
{
	// Your code here
}

void onCheckedLEDAlarmAuto(lv_event_t * e)
{
	// Your code here
}

void onUncheckedLEDAlarmAuto(lv_event_t * e)
{
	// Your code here
}

void onCheckedCurrentLowAuto(lv_event_t * e)
{
	// Your code here
}

void onUncheckedCurrentLowAuto(lv_event_t * e)
{
	// Your code here
}

void onCheckedCurrentHighAuto(lv_event_t * e)
{
	// Your code here
}

void onUncheckedCurrentHighAuto(lv_event_t * e)
{
	// Your code here
}

void onCheckedDischargeAuto(lv_event_t * e)
{
	// Your code here
}

void onUncheckedDischargeAuto(lv_event_t * e)
{
	// Your code here
}

void onCheckedLogAuto(lv_event_t * e)
{
	// Your code here
}

void onUncheckedLogAuto(lv_event_t * e)
{
	// Your code here
}

void onClickedButtonSendCommandAuto(lv_event_t * e)
{
    // Your code here
    UNI_AUTO_UI val;
    val.Bits.Prog = lv_obj_has_state(ui_CheckboxProgAuto, LV_STATE_CHECKED);
    val.Bits.LED = lv_obj_has_state(ui_CheckboxLEDAuto, LV_STATE_CHECKED);
    val.Bits.AlarmLED = lv_obj_has_state(ui_CheckboxLEDAlarmAuto, LV_STATE_CHECKED);
    val.Bits.CurrLow = lv_obj_has_state(ui_CheckboxCurrentLowAuto, LV_STATE_CHECKED);
    val.Bits.CurrHigh = lv_obj_has_state(ui_CheckboxCurrentHighAuto, LV_STATE_CHECKED);
    val.Bits.DisCharge = lv_obj_has_state(ui_CheckboxDischargeAuto, LV_STATE_CHECKED);
    val.Bits.Log = lv_obj_has_state(ui_CheckboxLogAuto, LV_STATE_CHECKED);
    g_controller->onClickedButtonSendCommandAuto(val);
    show_toast("Send command", 3000);
}

void onClickedButtonMoveToSceenMainProg(lv_event_t * e)
{
    g_custom_ui->SetisDisplayedData(static_cast<uint16_t>(SCREEN_NUMBER::MAIN), false);
    g_custom_ui->SetCurrentScreen(static_cast<uint16_t>(SCREEN_NUMBER::MAIN));
    g_controller->onClickedButtonMoveToSceenMainProg();
}

void onClickedButtonSendCommandProg(lv_event_t * e)
{
	// Your code here
    g_controller->onClickedButtonSendCommandProg();
    show_toast("Send command", 3000);
}

void onClickedButtonMoodSaveProg(lv_event_t * e)
{
	// Your code here
    lv_obj_set_style_bg_color(ui_ButtonMoodSaveProg, lv_color_hex(0x626262), LV_PART_MAIN);
    lv_obj_set_style_bg_grad_color(ui_ButtonMoodSaveProg, lv_color_hex(0x3D3D3D), LV_PART_MAIN);
    lv_obj_set_style_bg_color(ui_ButtonMoodONProg, lv_color_hex(0x626262), LV_PART_MAIN);
    lv_obj_set_style_bg_grad_color(ui_ButtonMoodONProg, lv_color_hex(0x3D3D3D), LV_PART_MAIN);
    lv_obj_set_style_bg_color(ui_ButtonMoodOFFProg, lv_color_hex(0x626262), LV_PART_MAIN);
    lv_obj_set_style_bg_grad_color(ui_ButtonMoodOFFProg, lv_color_hex(0x3D3D3D), LV_PART_MAIN);
    lv_obj_set_style_bg_color(ui_ButtonMoodSaveProg, lv_color_hex(0x00FF00), LV_PART_MAIN);
    lv_obj_set_style_bg_grad_color(ui_ButtonMoodSaveProg, lv_color_hex(0x223A15), LV_PART_MAIN);
    g_controller->onClickedButtonMoodSaveProg();
}

void onClickedButtonMoodONProg(lv_event_t * e)
{
	// Your code here
    lv_obj_set_style_bg_color(ui_ButtonMoodSaveProg, lv_color_hex(0x626262), LV_PART_MAIN);
    lv_obj_set_style_bg_grad_color(ui_ButtonMoodSaveProg, lv_color_hex(0x3D3D3D), LV_PART_MAIN);
    lv_obj_set_style_bg_color(ui_ButtonMoodONProg, lv_color_hex(0x626262), LV_PART_MAIN);
    lv_obj_set_style_bg_grad_color(ui_ButtonMoodONProg, lv_color_hex(0x3D3D3D), LV_PART_MAIN);
    lv_obj_set_style_bg_color(ui_ButtonMoodOFFProg, lv_color_hex(0x626262), LV_PART_MAIN);
    lv_obj_set_style_bg_grad_color(ui_ButtonMoodOFFProg, lv_color_hex(0x3D3D3D), LV_PART_MAIN);
    lv_obj_set_style_bg_color(ui_ButtonMoodONProg, lv_color_hex(0x00FF00), LV_PART_MAIN);
    lv_obj_set_style_bg_grad_color(ui_ButtonMoodONProg, lv_color_hex(0x223A15), LV_PART_MAIN);
    g_controller->onClickedButtonMoodONProg();
}

void onClickedButtonMoodOFFProg(lv_event_t * e)
{
	// Your code here
    lv_obj_set_style_bg_color(ui_ButtonMoodSaveProg, lv_color_hex(0x626262), LV_PART_MAIN);
    lv_obj_set_style_bg_grad_color(ui_ButtonMoodSaveProg, lv_color_hex(0x3D3D3D), LV_PART_MAIN);
    lv_obj_set_style_bg_color(ui_ButtonMoodONProg, lv_color_hex(0x626262), LV_PART_MAIN);
    lv_obj_set_style_bg_grad_color(ui_ButtonMoodONProg, lv_color_hex(0x3D3D3D), LV_PART_MAIN);
    lv_obj_set_style_bg_color(ui_ButtonMoodOFFProg, lv_color_hex(0x626262), LV_PART_MAIN);
    lv_obj_set_style_bg_grad_color(ui_ButtonMoodOFFProg, lv_color_hex(0x3D3D3D), LV_PART_MAIN);
    lv_obj_set_style_bg_color(ui_ButtonMoodOFFProg, lv_color_hex(0xFF0000), LV_PART_MAIN);
    lv_obj_set_style_bg_grad_color(ui_ButtonMoodOFFProg, lv_color_hex(0x470000), LV_PART_MAIN);
    g_controller->onClickedButtonMoodOFFProg();
}

void onClickedButtonShareOFFProg(lv_event_t * e)
{
	// Your code here
    lv_obj_set_style_bg_color(ui_ButtonShareOFFProg, lv_color_hex(0x626262), LV_PART_MAIN);
    lv_obj_set_style_bg_grad_color(ui_ButtonShareOFFProg, lv_color_hex(0x3D3D3D), LV_PART_MAIN);
    lv_obj_set_style_bg_color(ui_ButtonShare12D5VProg, lv_color_hex(0x626262), LV_PART_MAIN);
    lv_obj_set_style_bg_grad_color(ui_ButtonShare12D5VProg, lv_color_hex(0x3D3D3D), LV_PART_MAIN);
    lv_obj_set_style_bg_color(ui_ButtonShare12D3VProg, lv_color_hex(0x626262), LV_PART_MAIN);
    lv_obj_set_style_bg_grad_color(ui_ButtonShare12D3VProg, lv_color_hex(0x3D3D3D), LV_PART_MAIN);
    lv_obj_set_style_bg_color(ui_ButtonShareOFFProg, lv_color_hex(0xFF0000), LV_PART_MAIN);
    lv_obj_set_style_bg_grad_color(ui_ButtonShareOFFProg, lv_color_hex(0x470000), LV_PART_MAIN);
    g_controller->onClickedButtonShareOFFProg();
}

void onClickedButtonShare12D5VProg(lv_event_t * e)
{
	// Your code here
    lv_obj_set_style_bg_color(ui_ButtonShareOFFProg, lv_color_hex(0x626262), LV_PART_MAIN);
    lv_obj_set_style_bg_grad_color(ui_ButtonShareOFFProg, lv_color_hex(0x3D3D3D), LV_PART_MAIN);
    lv_obj_set_style_bg_color(ui_ButtonShare12D5VProg, lv_color_hex(0x626262), LV_PART_MAIN);
    lv_obj_set_style_bg_grad_color(ui_ButtonShare12D5VProg, lv_color_hex(0x3D3D3D), LV_PART_MAIN);
    lv_obj_set_style_bg_color(ui_ButtonShare12D3VProg, lv_color_hex(0x626262), LV_PART_MAIN);
    lv_obj_set_style_bg_grad_color(ui_ButtonShare12D3VProg, lv_color_hex(0x3D3D3D), LV_PART_MAIN);
    lv_obj_set_style_bg_color(ui_ButtonShare12D5VProg, lv_color_hex(0x00FF00), LV_PART_MAIN);
    lv_obj_set_style_bg_grad_color(ui_ButtonShare12D5VProg, lv_color_hex(0x223A15), LV_PART_MAIN);
    g_controller->onClickedButtonShare12D5VProg();
}

void onClickedButtonShare12D3VProg(lv_event_t * e)
{
	// Your code here
    lv_obj_set_style_bg_color(ui_ButtonShareOFFProg, lv_color_hex(0x626262), LV_PART_MAIN);
    lv_obj_set_style_bg_grad_color(ui_ButtonShareOFFProg, lv_color_hex(0x3D3D3D), LV_PART_MAIN);
    lv_obj_set_style_bg_color(ui_ButtonShare12D5VProg, lv_color_hex(0x626262), LV_PART_MAIN);
    lv_obj_set_style_bg_grad_color(ui_ButtonShare12D5VProg, lv_color_hex(0x3D3D3D), LV_PART_MAIN);
    lv_obj_set_style_bg_color(ui_ButtonShare12D3VProg, lv_color_hex(0x626262), LV_PART_MAIN);
    lv_obj_set_style_bg_grad_color(ui_ButtonShare12D3VProg, lv_color_hex(0x3D3D3D), LV_PART_MAIN);
    lv_obj_set_style_bg_color(ui_ButtonShare12D3VProg, lv_color_hex(0x00FF00), LV_PART_MAIN);
    lv_obj_set_style_bg_grad_color(ui_ButtonShare12D3VProg, lv_color_hex(0x223A15), LV_PART_MAIN);
    g_controller->onClickedButtonShare12D3VProg();
}

void onClickedButtonUnitWATTProg(lv_event_t * e)
{
	// Your code here
    lv_obj_set_style_bg_color(ui_ButtonUnitWATTProg, lv_color_hex(0x626262), LV_PART_MAIN);
    lv_obj_set_style_bg_grad_color(ui_ButtonUnitWATTProg, lv_color_hex(0x3D3D3D), LV_PART_MAIN);
    lv_obj_set_style_bg_color(ui_ButtonUnitAMPProg, lv_color_hex(0x626262), LV_PART_MAIN);
    lv_obj_set_style_bg_grad_color(ui_ButtonUnitAMPProg, lv_color_hex(0x3D3D3D), LV_PART_MAIN);
    lv_obj_set_style_bg_color(ui_ButtonUnitWATTProg, lv_color_hex(0x00FF00), LV_PART_MAIN);
    lv_obj_set_style_bg_grad_color(ui_ButtonUnitWATTProg, lv_color_hex(0x223A15), LV_PART_MAIN);
    g_controller->onClickedButtonUnitWATTProg();
}

void onClickedButtonUnitAMPProg(lv_event_t * e)
{
	// Your code here
    lv_obj_set_style_bg_color(ui_ButtonUnitWATTProg, lv_color_hex(0x626262), LV_PART_MAIN);
    lv_obj_set_style_bg_grad_color(ui_ButtonUnitWATTProg, lv_color_hex(0x3D3D3D), LV_PART_MAIN);
    lv_obj_set_style_bg_color(ui_ButtonUnitAMPProg, lv_color_hex(0x626262), LV_PART_MAIN);
    lv_obj_set_style_bg_grad_color(ui_ButtonUnitAMPProg, lv_color_hex(0x3D3D3D), LV_PART_MAIN);
    lv_obj_set_style_bg_color(ui_ButtonUnitAMPProg, lv_color_hex(0x00FF00), LV_PART_MAIN);
    lv_obj_set_style_bg_grad_color(ui_ButtonUnitAMPProg, lv_color_hex(0x223A15), LV_PART_MAIN);
    g_controller->onClickedButtonUnitAMPProg();
}

void onClickedButtonMoveToSceenMainBat(lv_event_t * e)
{
    g_custom_ui->SetisDisplayedData(static_cast<uint16_t>(SCREEN_NUMBER::MAIN), false);
    g_custom_ui->SetCurrentScreen(static_cast<uint16_t>(SCREEN_NUMBER::MAIN));
    g_controller->onClickedButtonMoveToSceenMainBat();
}

void onCheckedSaveLogBat(lv_event_t * e)
{
	// Your code here
}

void onUncheckedSaveLogBat(lv_event_t * e)
{
	// Your code here
}

void onClickedButtonSendCommandBat(lv_event_t * e)
{
	// Your code here
    UNI_BAT_UI val;
    val.Bits.Log = lv_obj_has_state(ui_CheckboxSaveLogBat, LV_STATE_CHECKED);
    val.Bits.First = lv_dropdown_get_selected(ui_DropdownFirstBat);
    val.Bits.End = lv_dropdown_get_selected(ui_DropdownEndBat);
    val.Bits.Cycle = lv_dropdown_get_selected(ui_DropdownCycleBat);
    g_controller->onClickedButtonSendCommandBat(val);
    show_toast("Send command", 3000);
}

void onScreenLoadedUpdating(lv_event_t * e)
{
    Serial.println("Update Screen Loaded");
}