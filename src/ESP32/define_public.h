#ifndef DEFINE_PUBLIC_H
#define DEFINE_PUBLIC_H

#include <stdint.h>
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"
#include "lvgl.h"

typedef int8_t         INT8;
typedef int16_t        INT16;
typedef int32_t        INT32;
typedef int64_t        INT64;

typedef uint8_t        UINT8;
typedef uint16_t       UINT16;
typedef uint32_t       UINT32;
typedef uint64_t       UINT64;

#define TIMEOUT_HEARTBEAT 5

enum class SCREEN_NUMBER
{
    MAIN,
    MANUAL,
    AUTO,
    PROG,
    BAT,
    PROGRESS,
    CONFIG,
    LEN
};

enum class STATE_WIFI
{
    ST_NONE,
    ST_DISCONNECTED,
    ST_CONNECTING,
    ST_CONNECTED,
    ST_WAIT,
    LEN
};

typedef struct STC_WIFI
{
    char ssid[36] = {0};
    char pwd[36] = {0};
    UINT8 ServerIP[4] = {0, 0, 0, 0};
}STC_WIFI;

typedef struct STC_CONFIG
{
    STC_WIFI wifi;
}STC_CONFIG;

// extern var
extern xSemaphoreHandle g_busMutex;
extern lv_timer_t* g_reft_timer;
extern STC_CONFIG g_config_load;
extern STC_CONFIG g_config_save;

// function 
bool ReadConfigFromFlash();
bool WriteConfigToFlash();
void show_toast(const char* msg, uint32_t duration_ms);
#endif