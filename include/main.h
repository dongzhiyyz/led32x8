#ifndef __MAIN_H__
#define __MAIN_H__


/****************************************************************************************/
/****************************************************************************************/


#include <FastLED.h>
#include <Preferences.h>
#include <HTTPUpdate.h>
#include "ArduinoJson.h"

#include "api_id.h"
#include "logger.h"


typedef uint8_t   u8;
typedef uint16_t  u16;
typedef uint32_t  u32;
typedef int8_t    s8;
typedef int16_t   s16;
typedef int32_t   s32;

typedef volatile uint8_t  vu8;
typedef volatile uint16_t vu16;
typedef volatile uint32_t vu32;
typedef volatile int8_t   vs8;
typedef volatile int16_t  vs16;
typedef volatile int32_t  vs32;


/****************************************************************************************/
/****************************************************************************************/


typedef enum
{
  WIFI_CONNECTING,
  WIFI_CONNECTED,
  WIFI_CONNECT_FAILED,
  WIFI_IDLE,
} WifiStateTypeDef;


typedef enum
{
  MOVE_UP,
  MOVE_DOWN,
  MOVE_LEFT,
  MOVE_RIGHT,
} MoveDirTypeDef;


// 定义状态枚举
typedef enum
{
  MENU_EFFECT,
  MENU_BRIGHTNESS,
  MENU_WIFI_CONFIG,

  MENU_COUNT, // 用于计数总的状态数
} MenuTypeDef;

typedef enum
{
  EFF_LOGO,
  EFF_WIFI_CONNECT,
  
  EFF_REAL_TIME,
  EFF_TIME_WEATHER,
  EFF_ADC_FFT,
  EFF_RAIN,
  EFF_TEMP_HUM,

  EFF_COUNT, // 用于计数总的状态数
} EffectTypeDef;


typedef struct
{
  u32 time_color_ofs;
  String ssid;
  String pass_word;
  String longitude;
  String latitude;
  String adcode;
  String fw_version;
  u8 brightness;
} SaveDataTypeDef;


/****************************************************************************************/
/****************************************************************************************/


#define range(min_, num_, max_) (min_ < num_ && num_ <= max_)
// #define count(val)                (sizeof(val) / sizeof(val[0]))  

#define dbg_reset digitalWrite(13, 0)
#define debug_set digitalWrite(13, 1)

// LED
#define PIN_LED             9
#define LED_ROTATION        0
#define LED_ROW             8
#define LED_COL             32
#define LED_NUM             (LED_ROW * LED_COL)

#define SYS_INTERVAL_0      450
#define SYS_INTERVAL_OFS_0  SYS_INTERVAL_0 >> 1

// user key
#define PIN_MENU_KEY        10
#define PIN_EFF_ADD_KEY     6
#define PIN_EFF_SUB_KEY     7

// Temperature + humidity
#define   PIN_SCL     5
#define   PIN_SDA     4
#define   SYS_FREQ    1000 // 1kHz

// 定义函数指针类型
typedef void (*StateFunc)();

extern DRAM_ATTR    vu32  sys_cnt;
extern DRAM_ATTR    u8    sys_init_ok;
extern              u8    sys_mode_change_init;
extern              char  led_show_text[20];
extern DRAM_ATTR    CRGB  leds[LED_NUM];
extern DRAM_ATTR    u32   leds_data[LED_COL][LED_ROW];
extern              s8    current_menu;
extern              s8    current_eff;
extern Preferences        preferences;
extern SaveDataTypeDef    save_data;

extern u8 user_wifi_config_flag;

/****************************************************************************************/
/****************************************************************************************/


bool sys_interval(u16 cycle_ms, u16 sys_ms = 0);
u32 int2rgb(u32 value);

u8 ota_update_check();
u8 http_client(const char *url, JsonDocument *doc);


/****************************************************************************************/
/****************************************************************************************/


#endif //__MAIN_H__
