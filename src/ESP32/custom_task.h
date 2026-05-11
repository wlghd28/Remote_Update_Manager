#ifndef CUSTOM_TASK_H
#define CUSTOM_TASK_H

class Custom_Task
{
public:
    Custom_Task();
    ~Custom_Task();

private:

public:
    void Init();
    static void Custom_Task_LVGL_CustomUI(void *param);                     // LVGL event (CustomUI) (CPU1)
    static void Custom_Task_ScalingData_CustomUI(void *param);              // Scaling Data (CustomUI) (CPU1)
    static void Custom_Task_RecvData_Controller(void *param);               // 시리얼 수신 (Controller) (CPU0)
    static void Custom_Task_ProcessCmd_File_Controller(void *param);        // 시리얼 송신 (Controller) (CPU1)
    static void Custom_Task_ProcessCmd_Ctrl_Controller(void *param);        // 시리얼 송신 (Controller) (CPU1)
    static void Custom_Task_ProcessCommbuf_Controller(void *param);         // 시리얼 수신데이터 처리 (Controller) (CPU1)
    static void Custom_Task_ProcessRecvData_Controller(void *param);        // 시리얼 수신명령 처리 (Controller) (CPU1)
    static void Custom_Task_HeartBeat_Controller(void *param);              // HeartBeat (Controller) (CPU1)
    static void Custom_Task_RecvData_User(void *param);                     // WiFi 수신 (User) (CPU0)
    static void Custom_Task_ProcessCmd_User(void *param);                   // WiFi 송신 (User) (CPU1)
    static void Custom_Task_ProcessCommbuf_User(void *param);               // WiFi 수신데이터 처리 (User)(CPU1)
    static void Custom_Task_ProcessRecvData_User(void *param);              // WiFi 수신명령 처리 (User) (CPU1)
    static void Custom_Task_HeartBeat_User(void *param);                    // HeartBeat (User) (CPU1)
    static void Custom_Task_WiFi(void *param);                              // WiFi (CPU0)
    // static void Custom_Task_BLE(void *param);                            // BLE (CPU1)
};

extern Custom_Task *g_custom_task;
#endif