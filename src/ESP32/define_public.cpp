#include "define_public.h"
#include <Preferences.h>

// extern define
xSemaphoreHandle g_busMutex;
Preferences g_prefs;
lv_timer_t* g_reft_timer;
STC_CONFIG g_config_load;
STC_CONFIG g_config_save;

// static var
static lv_obj_t* toast_obj;
static lv_timer_t* toast_timer;

bool ReadConfigFromFlash()
{
    g_prefs.begin("config", true); // Read-only
    size_t len = g_prefs.getBytesLength("all");
    if (len != sizeof(STC_CONFIG)) {
        g_prefs.end();
        Serial.println("Fail to read config");
        return false; // 데이터 없음 또는 구조체 변경됨
    }
    g_prefs.getBytes("all", &g_config_load, sizeof(STC_CONFIG));
    g_prefs.end();
    Serial.printf("%s\n", g_config_load.wifi.ssid);
    Serial.printf("%s\n", g_config_load.wifi.pwd);
    return true;
}

bool WriteConfigToFlash()
{
    if(!g_prefs.begin("config", false)){ // RW 모드
        Serial.println("Fail to write config");
        return false;
    }
    g_prefs.putBytes("all", &g_config_save, sizeof(STC_CONFIG));
    g_prefs.end();
    return true;
}

static void toast_timer_cb(lv_timer_t* timer)
{
    if (toast_obj)
    {
        lv_obj_del(toast_obj);
        toast_obj = NULL;
    }
    toast_timer = NULL;
}

void show_toast(const char* msg, uint32_t duration_ms)
{
    // 기존 토스트 제거
    if (toast_obj)
    {
        lv_obj_del(toast_obj);
        toast_obj = NULL;
    }
    if (toast_timer)
    {
        lv_timer_del(toast_timer);
        toast_timer = NULL;
    }

    // 컨테이너 생성
    toast_obj = lv_obj_create(lv_scr_act());
    lv_obj_set_size(toast_obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
    lv_obj_set_style_radius(toast_obj, 10, 0);
    lv_obj_set_style_bg_color(toast_obj, lv_color_black(), 0);
    lv_obj_set_style_bg_opa(toast_obj, LV_OPA_70, 0);
    lv_obj_set_style_pad_all(toast_obj, 10, 0);

    // 화면 중앙
    lv_obj_center(toast_obj);   // = lv_obj_align(..., CENTER)

    // 라벨
    lv_obj_t* label = lv_label_create(toast_obj);
    lv_label_set_text(label, msg);
    lv_obj_set_style_text_color(label, lv_color_white(), 0);

    // 라벨도 중앙
    lv_obj_center(label);

    // 자동 삭제 타이머
    toast_timer = lv_timer_create(toast_timer_cb, duration_ms, NULL);
}