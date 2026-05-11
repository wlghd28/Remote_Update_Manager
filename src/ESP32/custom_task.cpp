#include "custom_task.h"
#include "custom_wifi.h"
#include "custom_ble.h"
#include "custom_ui.h"
#include "controller.h"
#include "user.h"
#include <Arduino.h>
#include "freertos/task.h"

Custom_Task::Custom_Task()
{
    Init();
}

Custom_Task::~Custom_Task()
{
}

void Custom_Task::Init()
{
    uint8_t priority = 0;

    //Serial.println(xTaskCreatePinnedToCore(Custom_Task_LVGL_CustomUI, "Custom_Task_LVGL_CustomUI", 8192, g_custom_ui, priority + 3, NULL, 1));
    delay(500);
    Serial.println(xTaskCreatePinnedToCore(Custom_Task_ScalingData_CustomUI, "Custom_Task_ScalingData_CustomUI", 1024, g_custom_ui, priority, NULL, 1));
    delay(500);
    Serial.println(xTaskCreatePinnedToCore(Custom_Task_RecvData_Controller, "Custom_Task_RecvData_Controller", 4096, g_controller, priority + 1, NULL,  0)); 
    delay(500); 
    Serial.println(xTaskCreatePinnedToCore(Custom_Task_ProcessCmd_File_Controller, "Custom_Task_ProcessCmd_File_Controller", 4096, g_controller, priority, NULL,  1)); 
    delay(500); 
    Serial.println(xTaskCreatePinnedToCore(Custom_Task_ProcessCmd_Ctrl_Controller, "Custom_Task_ProcessCmd_Ctrl_Controller", 4096, g_controller, priority, NULL,  1)); 
    delay(500); 
    Serial.println(xTaskCreatePinnedToCore(Custom_Task_ProcessCommbuf_Controller, "Custom_Task_ProcessCommbuf_Controller", 2048, g_controller, priority + 1, NULL,  1));  
    delay(500); 
    Serial.println(xTaskCreatePinnedToCore(Custom_Task_ProcessRecvData_Controller, "Custom_Task_ProcessRecvData_Controller", 4096, g_controller, priority + 2, NULL,  1));  
    delay(500); 
    Serial.println(xTaskCreatePinnedToCore(Custom_Task_HeartBeat_Controller, "Custom_Task_HeartBeat_Controller", 1024, g_controller, priority, NULL,  1));  
    delay(500); 
    Serial.println(xTaskCreatePinnedToCore(Custom_Task_RecvData_User, "Custom_Task_RecvData_User", 4096, g_user, priority + 1, NULL,  0));  
    delay(500); 
    Serial.println(xTaskCreatePinnedToCore(Custom_Task_ProcessCmd_User, "Custom_Task_ProcessCmd_User", 4096, g_user, priority, NULL,  1));  
    delay(500); 
    Serial.println(xTaskCreatePinnedToCore(Custom_Task_ProcessCommbuf_User, "Custom_Task_ProcessCommbuf_User", 2048, g_user, priority + 1, NULL,  1));  
    delay(500); 
    Serial.println(xTaskCreatePinnedToCore(Custom_Task_ProcessRecvData_User, "Custom_Task_ProcessRecvData_User", 4096, g_user, priority + 2, NULL,  1));  
    delay(500); 
    Serial.println(xTaskCreatePinnedToCore(Custom_Task_HeartBeat_User, "Custom_Task_HeartBeat_User", 2048, g_user, priority, NULL,  1));  
    delay(500); 
    xTaskCreatePinnedToCore(Custom_Task_WiFi, "Custom_Task_WiFi", 2048, g_custom_wifi, priority, NULL, 1);  
    delay(500);
    //xTaskCreatePinnedToCore(Custom_Task_BLE, "Custom_Task_BLE", 4096, g_custom_ble, priority, NULL,  1);  
    //delay(500); 
}

void Custom_Task::Custom_Task_LVGL_CustomUI(void *param)
{
    Serial.println("LVGL");
    while(1)
    {
        ((Custom_UI *)param)->MainLoop();
        vTaskDelay(5);
    }
}

void Custom_Task::Custom_Task_ScalingData_CustomUI(void *param)
{
    Serial.println("ScalingData");
    while(1)
    {
        ((Custom_UI *)param)->ScalingData();
        //Serial.println("ScalingData");
        vTaskDelay(1000);
    }
}

void Custom_Task::Custom_Task_RecvData_Controller(void *param)
{
    Serial.println("RecvData_Controller");
    while(1)
    {
        ((Controller *)param)->RecvData();
        //Serial.println("RecvData_Controller");
        vTaskDelay(10);
    }
}

void Custom_Task::Custom_Task_ProcessCmd_File_Controller(void *param)
{
    Serial.println("ProcessCmd_File_Controller");
    while(1)
    {
        ((Controller *)param)->ProcessCmd_File();
        //Serial.println("ProcessCmd_File_Controller");
        vTaskDelay(10);
    }
}

void Custom_Task::Custom_Task_ProcessCmd_Ctrl_Controller(void *param)
{
    Serial.println("ProcessCmd_Ctrl_Controller");
    while(1)
    {
        ((Controller *)param)->ProcessCmd_Ctrl();
        //Serial.println("ProcessCmd_Ctrl_Controller");
        vTaskDelay(10);
    }
}

void Custom_Task::Custom_Task_ProcessCommbuf_Controller(void *param)
{
    uint8_t *TempBuf; // Temp Data array
    uint8_t *ByteStuffingBuf; // ByteStuffingBuf Data array
    TempBuf = (uint8_t *)heap_caps_malloc(1024 * sizeof(uint8_t), MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
    ByteStuffingBuf = (uint8_t *)heap_caps_malloc(1024 * sizeof(uint8_t), MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);

    while(1)
    {
        vTaskDelay(10);
        if(g_user->GetisUpdating_User()) continue;
        ((Controller *)param)->ProcessCommbuf(TempBuf, ByteStuffingBuf);
        //Serial.println("ProcessCommbuf_Controller");
    }

    if(TempBuf) heap_caps_free(TempBuf);
    if(ByteStuffingBuf) heap_caps_free(ByteStuffingBuf);
}

void Custom_Task::Custom_Task_ProcessRecvData_Controller(void *param)
{
    Serial.println("ProcessRecvData_Controller");
    while(1)
    {
        vTaskDelay(10);
        if(g_user->GetisUpdating_User()) continue;
        ((Controller *)param)->ProcessRecvData();
        //Serial.println("ProcessRecvData_Controller");
    }
}

void Custom_Task::Custom_Task_HeartBeat_Controller(void *param)
{
    Serial.println("HeartBeat_Controller");
    while(1)
    {
        ((Controller *)param)->MonitoringHeartBeat();
        //Serial.println("HeartBeat_Controller");
        vTaskDelay(1000);
    }
}

void Custom_Task::Custom_Task_RecvData_User(void *param)
{
    Serial.println("RecvDataUser");
    while(1)
    {
        ((User *)param)->RecvData();
        //Serial.println("RecvDataUser");
        vTaskDelay(1000);       
    }
}

void Custom_Task::Custom_Task_ProcessCmd_User(void *param)
{
    Serial.println("ProcessCmd_User");
    while(1)
    {
        ((User *)param)->ProcessCmd();
        //Serial.println("ProcessCmd_User");
        vTaskDelay(10);
    }
}

void Custom_Task::Custom_Task_ProcessCommbuf_User(void *param)
{
    uint8_t *TempBuf; // Temp Data array
    uint8_t *ByteStuffingBuf; // ByteStuffingBuf Data array
    TempBuf = (uint8_t *)heap_caps_malloc(1024 * sizeof(uint8_t), MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
    ByteStuffingBuf = (uint8_t *)heap_caps_malloc(1024 * sizeof(uint8_t), MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);

    Serial.println("ProcessCommbuf_User");

    while(1)
    {
        ((User *)param)->ProcessCommbuf(TempBuf, ByteStuffingBuf);
        //Serial.println("ProcessCommbuf_User");
        vTaskDelay(10);
    }

    if(TempBuf) heap_caps_free(TempBuf);
    if(ByteStuffingBuf) heap_caps_free(ByteStuffingBuf);
}

void Custom_Task::Custom_Task_ProcessRecvData_User(void *param)
{
    Serial.println("ProcessRecvData_User");
    while(1)
    {
        ((User *)param)->ProcessRecvData();
        //Serial.println("ProcessRecvData_User");
        vTaskDelay(10);
    }
}

void Custom_Task::Custom_Task_HeartBeat_User(void *param)
{
    Serial.println("HeartBeat_User");
    while(1)
    {
        ((User *)param)->SendData_HeartBeat(EN_CMD_UI::UI_CMD_STATUS);
        //Serial.println("HeartBeat_User");
        vTaskDelay(1000);
    }
}

void Custom_Task::Custom_Task_WiFi(void *param)
{
    while(1)
    {
        ((Custom_WiFi *)param)->OnThread_WiFi();
        vTaskDelay(500);
    }
}

// void Custom_Task::Custom_Task_BLE(void *param)
// {
//     while(1)
//     {
//         ((Custom_BLE *)param)->OnThread_BLE();
//         vTaskDelay(500);
//     }
// }
