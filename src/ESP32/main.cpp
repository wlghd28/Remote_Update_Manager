#include <Arduino.h>
#include <lvgl.h>
#include <ui.h>
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"

//#define TFT_BL 2
#define GFX_LIBRARY 1   // 0:ArduinoGFX, 1:LovyanGFX

#if !GFX_LIBRARY
#include <Arduino_GFX_Library.h>
Arduino_ESP32RGBPanel *bus = new Arduino_ESP32RGBPanel(
    GFX_NOT_DEFINED /* CS */, GFX_NOT_DEFINED /* SCK */, GFX_NOT_DEFINED /* SDA */,
    41 /* DE */, 40 /* VSYNC */, 39 /* HSYNC */, 42 /* PCLK */,
    14 /* R0 */, 21 /* R1 */, 47 /* R2 */, 48 /* R3 */, 45 /* R4 */,
    9 /* G0 */, 46 /* G1 */, 3 /* G2 */, 8 /* G3 */, 16 /* G4 */, 1 /* G5 */,
    15 /* B0 */, 7 /* B1 */, 6 /* B2 */, 5 /* B3 */, 4 /* B4 */
);

Arduino_RPi_DPI_RGBPanel *gfx = new Arduino_RPi_DPI_RGBPanel(
  bus,
//  800 /* width */, 0 /* hsync_polarity */, 8/* hsync_front_porch */, 2 /* hsync_pulse_width */, 43/* hsync_back_porch */,
//  480 /* height */, 0 /* vsync_polarity */, 8 /* vsync_front_porch */, 2/* vsync_pulse_width */, 12 /* vsync_back_porch */,
//  1 /* pclk_active_neg */, 16000000 /* prefer_speed */, true /* auto_flush */);

    800 /* width */, 0 /* hsync_polarity */, 210 /* hsync_front_porch */, 30 /* hsync_pulse_width */, 16 /* hsync_back_porch */,
    480 /* height */, 0 /* vsync_polarity */, 22 /* vsync_front_porch */, 13 /* vsync_pulse_width */, 10 /* vsync_back_porch */,
    1 /* pclk_active_neg */, 12000000 /* prefer_speed */, true /* auto_flush */);
#include "touch.h"
#else
#include "lgfx_conf.h"
LGFX gfx;
#endif

// custom
// header
//#include "custom_ble.h"
#include "custom_wifi.h"
#include "user.h"
#include "controller.h"
#include "custom_ui.h"
#include "custom_task.h"
#include "define_public.h"

// define
#define LCD_W 800
#define LCD_H 480
#define LCD_BUF_LINE 24
#define RX_CONTROLLER 18
#define TX_CONTROLLER 17

// custom global var
Custom_WiFi *g_custom_wifi;
//Custom_BLE *g_custom_ble;
User *g_user;
Controller *g_controller;
Custom_UI *g_custom_ui;
Custom_Task *g_custom_task;
// volatile bool g_vsync_flag = false;
// portMUX_TYPE vsyncMux = portMUX_INITIALIZER_UNLOCKED;
//

/*Change to your screen resolution*/
static const uint16_t screenWidth  = 800;
static const uint16_t screenHeight = 480;

enum { SCREENBUFFER_SIZE_PIXELS = screenWidth * screenHeight / 10 };

// ================= LVGL =================
#if !GFX_LIBRARY
static lv_color_t *g_draw_buf1;
static lv_color_t *g_draw_buf2;
#else
//static lgfx::rgb565_t g_draw_buf1[SCREENBUFFER_SIZE_PIXELS];
//static lgfx::rgb565_t g_draw_buf2[SCREENBUFFER_SIZE_PIXELS];
static lgfx::rgb565_t *g_draw_buf1;
static lgfx::rgb565_t *g_draw_buf2;
#endif

#if LV_USE_LOG != 0
/* Serial debugging */
void my_print(const char * buf)
{
    Serial.printf(buf);
    Serial.flush();
}
#endif

// void IRAM_ATTR vsync_isr()
// {
//     portENTER_CRITICAL_ISR(&vsyncMux);
//     g_vsync_flag = true;
//     portEXIT_CRITICAL_ISR(&vsyncMux);
// }

/* Display flushing */
void my_disp_flush (lv_display_t *disp, const lv_area_t *area, uint8_t *pixelmap)
{
#if !GFX_LIBRARY
    uint32_t w = (area->x2 - area->x1 + 1);
    uint32_t h = (area->y2 - area->y1 + 1);

#if (LV_COLOR_16_SWAP != 0)
    gfx->draw16bitBeRGBBitmap(area->x1, area->y1, (uint16_t *)pixelmap, w, h);
#else
    gfx->draw16bitRGBBitmap(area->x1, area->y1, (uint16_t *)pixelmap, w, h);
#endif
    lv_disp_flush_ready(disp);
#else
    uint32_t w = (area->x2 - area->x1 + 1);
    uint32_t h = (area->y2 - area->y1 + 1);

    gfx.pushImageDMA(area->x1, area->y1, w, h, (lgfx::rgb565_t*)pixelmap);
    gfx.waitDMA();

    lv_disp_flush_ready(disp);
#endif

//     uint32_t w = (area->x2 - area->x1 + 1);
//     uint32_t h = (area->y2 - area->y1 + 1);

//     static uint16_t line_buf[LCD_W];

//     // 전체 화면 폭 (LVGL 버퍼 기준)
//     uint32_t screen_w = screenWidth; // 800

//     for (int16_t row = 0; row < h; row++)
//     {
//         // 원본 줄 시작 포인터 계산
//         uint16_t *src_line = ((uint16_t *)pixelmap) + row * w;  

//         // 좌우 반전
//         for (int16_t col = 0; col < w; col++)
//         {
//             line_buf[col] = src_line[w - 1 - col];
//         }

//         // 회전된 좌표 계산
//         int16_t rotated_x = LCD_W - area->x2 - 1;
//         int16_t rotated_y = LCD_H - (area->y1 + row) - 1;

// #if (LV_COLOR_16_SWAP != 0)
//         gfx->draw16bitBeRGBBitmap(rotated_x, rotated_y, line_buf, w, 1);
// #else
//         gfx->draw16bitRGBBitmap(rotated_x, rotated_y, line_buf, w, 1);
// #endif
//     }

//     lv_disp_flush_ready(disp);
}

/*Read the touchpad*/
void my_touchpad_read(lv_indev_t * indev_driver, lv_indev_data_t * data)
{
#if !GFX_LIBRARY
    if (touch_has_signal())
    {
      if (touch_touched())
      {
        data->state = LV_INDEV_STATE_PR;

        /*Set the coordinates*/
        data->point.x = touch_last_x;
        data->point.y = touch_last_y;
        //Serial.print( "Data x " );
        //Serial.println( data->point.x );
        //Serial.print( "Data y " );
        //Serial.println( data->point.y );
      }
      else if (touch_released())
      {
        data->state = LV_INDEV_STATE_REL;
      }
    }
    else
    {
      data->state = LV_INDEV_STATE_REL;
    }
#else
    uint16_t touchX, touchY;

    data->state = LV_INDEV_STATE_REL;

    if(gfx.getTouch( &touchX, &touchY ) )
    {
        data->state = LV_INDEV_STATE_PR;

        /*Set the coordinates*/
        data->point.x = touchX;
        data->point.y = touchY;
    }
#endif
}

/*Set tick routine needed for LVGL internal timings*/
static uint32_t my_tick_get_cb (void) { return millis(); }

void setup()
{
    Serial.begin(115200); /* prepare for possible serial debug */
    Serial1.begin(115200, SERIAL_8N1, RX_CONTROLLER, TX_CONTROLLER);  /* communication to controller */
    delay(pdMS_TO_TICKS(300));
    Serial.println(esp_reset_reason());

    // custom
    ReadConfigFromFlash();
    delay(pdMS_TO_TICKS(100));
    //g_custom_ble = new Custom_BLE();
    g_custom_wifi = new Custom_WiFi();
    g_busMutex = xSemaphoreCreateMutex();
    delay(pdMS_TO_TICKS(500));  // 500ms ~ 1000ms
    //

    // String LVGL_Arduino = "Hello Arduino! ";
    // LVGL_Arduino += String('V') + lv_version_major() + "." + lv_version_minor() + "." + lv_version_patch();

    // Serial.println( LVGL_Arduino );
    // Serial.println( "I am LVGL_Arduino" );

#if LV_USE_LOG != 0
    lv_log_register_print_cb( my_print ); /* register print function for debugging */
#endif

#ifdef TFT_BL
    pinMode(TFT_BL, OUTPUT);
    digitalWrite(TFT_BL, HIGH);
    ledcSetup(0, 300, 8);
    ledcAttachPin(TFT_BL, 0);
    //ledcWrite(0, 255); /* Screen brightness can be modified by adjusting this parameter. (0-255) */
    //ledcWrite(0, 0);
    delay(pdMS_TO_TICKS(100));
#endif

#if !GFX_LIBRARY
    gfx->begin();

    // Init touch device
    pinMode(TOUCH_GT911_RST, OUTPUT);
    digitalWrite(TOUCH_GT911_RST, LOW);
    delay(10);
    digitalWrite(TOUCH_GT911_RST, HIGH);
    delay(10);
    touch_init();
    //  touch.setTouch( calData );
#else
    Wire.begin(GPIO_NUM_19, GPIO_NUM_20);   // 하드웨어 초기화 고정 (이거 없으면 WiFi 마비됨)
    delay(pdMS_TO_TICKS(10));               // 반드시 Wire.begin 먼저 하고 핀 설정 할 것!
    pinMode(GPIO_NUM_38, OUTPUT);
    digitalWrite(GPIO_NUM_38, LOW);
    delay(pdMS_TO_TICKS(10));
    digitalWrite(GPIO_NUM_38, HIGH);
    delay(pdMS_TO_TICKS(10));
     
    gfx.init();
    gfx.initDMA();
    //gfx->setBrightness(191);    // 0 ~ 255
    //gfx->setRotation(0);
    delay(pdMS_TO_TICKS(10));
#endif

    //pinMode(40, INPUT);
    //attachInterrupt(40, vsync_isr, RISING); 
    //delay(pdMS_TO_TICKS(10));


    lv_init();

#if !GFX_LIBRARY
    g_draw_buf1 = (lv_color_t *)heap_caps_malloc(LCD_W * LCD_BUF_LINE * sizeof(lv_color_t), MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT);
    g_draw_buf2 = (lv_color_t *)heap_caps_malloc(LCD_W * LCD_BUF_LINE * sizeof(lv_color_t), MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT);
    //g_draw_buf2 = nullptr;

    static lv_disp_t* disp;
    disp = lv_display_create( screenWidth, screenHeight );
    lv_display_set_buffers( disp, g_draw_buf1, g_draw_buf2, LCD_W * LCD_BUF_LINE * sizeof(lv_color_t),  LV_DISPLAY_RENDER_MODE_PARTIAL );
    lv_display_set_flush_cb( disp, my_disp_flush );
    //lv_display_set_rotation( disp, LV_DISPLAY_ROTATION_180 );
#else
    g_draw_buf1 = (lgfx::rgb565_t *)heap_caps_malloc(LCD_W * LCD_BUF_LINE * sizeof(lgfx::rgb565_t), MALLOC_CAP_DMA | MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT);
    g_draw_buf2 = (lgfx::rgb565_t *)heap_caps_malloc(LCD_W * LCD_BUF_LINE * sizeof(lgfx::rgb565_t), MALLOC_CAP_DMA | MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT);
    //g_draw_buf1 = (lgfx::rgb565_t *)heap_caps_malloc(LCD_W * LCD_BUF_LINE * sizeof(lgfx::rgb565_t), MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
    //g_draw_buf2 = (lgfx::rgb565_t *)heap_caps_malloc(LCD_W * LCD_BUF_LINE * sizeof(lgfx::rgb565_t), MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);

    if (g_draw_buf1 == nullptr || g_draw_buf2 == nullptr) {
        Serial.println("Failed to allocate double buffer in PSRAM!");
    }

    memset(g_draw_buf1, 0, LCD_W * LCD_BUF_LINE * sizeof(lgfx::rgb565_t));
    memset(g_draw_buf2, 0, LCD_W * LCD_BUF_LINE * sizeof(lgfx::rgb565_t));

    static lv_disp_t* disp;
    disp = lv_display_create( screenWidth, screenHeight );
    lv_display_set_buffers( disp, g_draw_buf1, g_draw_buf2, LCD_W * LCD_BUF_LINE * sizeof(lgfx::rgb565_t),  LV_DISPLAY_RENDER_MODE_PARTIAL);
    lv_display_set_flush_cb( disp, my_disp_flush );
    //lv_display_set_rotation( g_disp, LV_DISPLAY_ROTATION_180 );
#endif
    g_reft_timer = lv_display_get_refr_timer(disp);

    static lv_indev_t* indev;
    indev = lv_indev_create();
    lv_indev_set_type( indev, LV_INDEV_TYPE_POINTER );
    lv_indev_set_read_cb( indev, my_touchpad_read );
    lv_tick_set_cb( my_tick_get_cb );

    ui_init();

    // custom
    g_user = new User();
    g_controller = new Controller();
    g_custom_ui = new Custom_UI();
    g_custom_task = new Custom_Task();
    //

    delay(pdMS_TO_TICKS(100));
    //ledcWrite(0, 60);
    gfx.setBrightness(126);

    Serial.println( "Setup done" );
}

void loop() // loop는 CPU1 영역에서 돌아간다.
{
    //Serial.println("loop");
    // if (g_vsync_flag)
    // {
    //     portENTER_CRITICAL(&vsyncMux);
    //     g_vsync_flag = false;
    //     portEXIT_CRITICAL(&vsyncMux);

    //     lv_timer_handler();   // ← VSYNC 기준으로만 실행
    // }
    //gfx.waitDisplay();
    g_custom_ui->MainLoop();  
    lv_timer_handler(); /* let the GUI do its work */
    vTaskDelay(5);
}