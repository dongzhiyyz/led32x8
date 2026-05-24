#include "main.h"
#include <WiFi.h>
#include <AHT20.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "arduinoFFT.h"

#include "font.h"
#include "adc_fft.h"
#include "weather.h"
#include "temp_hum.h"
#include "wifi_operation.h"
#include "real_time.h"
#include "led_func.h"
#include "mqtt.h"

/****************************************************************************************/
/****************************** RTOS Task Handles *************************************/
TaskHandle_t xTask_system = NULL;
TaskHandle_t xTask_display = NULL;
TaskHandle_t xTask_fft = NULL;

/****************************************************************************************/
/****************************** Global Variables *************************************/
vu8 DRAM_ATTR sys_scheduling = 0;
vu32 DRAM_ATTR sys_cnt = 0;
u8 DRAM_ATTR sys_init_ok = 0;

vu16 DRAM_ATTR key_press_cnt = 0;
vu16 DRAM_ATTR key_press_trigger = 0;
u8 sys_mode_change_init = 0;

// Define the array of leds
char led_show_text[20];
CRGB DRAM_ATTR leds[LED_NUM];
u32 DRAM_ATTR leds_data[LED_COL][LED_ROW];

bool g_time_synced = false;
/****************************************************************************************/
/****************************************************************************************/

// 函数声明
// 一级菜单
void menu_effect();
void menu_brightness();
void menu_wifi_connect();
void menu_change();
void eff_change();

t_httpUpdate_return ota_update();

// RTOS任务函数
void vTask_SystemTick(void *pvParameters);
void vTask_DisplayUpdate(void *pvParameters);
void vTask_FFTSampling(void *pvParameters);
void vTask_MqttHeartBeat(void *pvParameters);

// 中断处理
void IRAM_ATTR key_press_isr();

// 当前状态变量
// s8 current_menu     = MENU_WIFI_CONFIG;
s8 current_menu = MENU_EFFECT;
s8 current_eff = EFF_LOGO;
// s8 current_eff      = EFF_WIFI_CONNECT;
// s8 current_eff      = EFF_TEMP_HUM;
Preferences preferences;
SaveDataTypeDef save_data;

u8 menu_makesure = 0;         // 一级菜单确认
s8 set_makesure = 0;          // 二级菜单确认
u8 user_wifi_config_flag = 0; // 用户配置wifi初始化

// 定义状态函数数组
StateFunc state_menu[] =
    {
        menu_effect,
        menu_brightness,
        menu_wifi_connect,
};

StateFunc state_eff[] =
    {
        eff_start_logo,
        eff_wifi_connect,
        eff_real_time,
        eff_time_weather,
        eff_adc_fft,
        eff_rain,
        eff_temp_hum,
};

void setup()
{
  LOGI("\n\n==== LED32x8 RTOS System Initializing ====\n");

  // flash get data
  preferences.begin("save_data");
  save_data.time_color_ofs = preferences.getUInt("time_color_ofs", 0);
  save_data.ssid = preferences.getString("ssid", "");
  save_data.pass_word = preferences.getString("pass_word", "");
  save_data.longitude = preferences.getString("longitude", "");
  save_data.latitude = preferences.getString("latitude", "");
  save_data.fw_version = preferences.getString("fw_version", "");
  save_data.adcode = preferences.getString("adcode", "");
  save_data.brightness = preferences.getUChar("brightness", 20);

  LOGI("time_color_ofs: %u\n", save_data.time_color_ofs);
  LOGI("ssid: %s, pass_word: %s, location: %s,%s, adcode: %s\n",
         save_data.ssid.c_str(),
         save_data.pass_word.c_str(),
         save_data.longitude.c_str(),
         save_data.latitude.c_str(),
         save_data.adcode.c_str());
  LOGI("Running fw version: %s\n", save_data.fw_version);
  LOGI("brightness: %d\n", save_data.brightness);

  // led init
  FastLED.addLeds<WS2812B, PIN_LED, GRB>(leds, LED_NUM);
  FastLED.setBrightness(save_data.brightness);

  // adc init
  pinMode(PIN_ADC_CHANNEL, ANALOG);
  analogReadResolution(12);
  analogSetAttenuation(ADC_0db);

  temp_comp_cnt = 0;
  Wire.begin(PIN_SDA, PIN_SCL);
  if (aht20.begin() == false)
    LOGE("AHT20 not detected. Please check wiring.\n");

  // GPIO/Key init
  pinMode(PIN_MENU_KEY, INPUT_PULLDOWN);
  pinMode(PIN_EFF_ADD_KEY, INPUT_PULLDOWN);
  pinMode(PIN_EFF_SUB_KEY, INPUT_PULLDOWN);
  attachInterrupt(PIN_MENU_KEY, &key_press_isr, RISING);
  attachInterrupt(PIN_EFF_ADD_KEY, &key_press_isr, RISING);
  attachInterrupt(PIN_EFF_SUB_KEY, &key_press_isr, RISING);
  
  key_press_cnt = SYS_FREQ >> 5;
  sys_init_ok = 0;  // 先设为0，任务创建后再设为1
  LOGI("==== Creating RTOS Tasks ====\n");

  // 创建系统定时器任务
  xTaskCreatePinnedToCore(
      vTask_SystemTick,      // 任务函数
      "SystemTick",          // 任务名称
      4096,                  // 栈大小
      NULL,                  // 参数
      2,                     // 优先级（高）
      &xTask_system,         // 任务句柄
      0                      // 核心ID（Core 0
  );

  // 创建显示更新任务
  // xTaskCreatePinnedToCore(
  //     vTask_DisplayUpdate,   // 任务函数
  //     "DisplayUpdate",       // 任务名称
  //     8192,                  // 栈大小
  //     NULL,                  // 参数
  //     1,                     // 优先级（中）
  //     &xTask_display,        // 任务句柄
  //     1                      // 核心ID（Core 0）
  // );

  // // 创建FFT采样任务（低优先级，Core 0）
  // xTaskCreatePinnedToCore(
  //     vTask_FFTSampling, // 任务函数
  //     "FFTSampling",     // 任务名称
  //     4096,              // 栈大小
  //     NULL,              // 参数
  //     0,                 // 优先级（低）
  //     &xTask_fft,        // 任务句柄
  //     0                  // 核心ID（Core 0）
  // );

  xTaskCreatePinnedToCore(
      vTask_MqttHeartBeat,
      "hb",
      4096,
      NULL,
      1,
      NULL,
      0);

  // 等待所有任务启动后再设置初始化完成标志
  vTaskDelay(pdMS_TO_TICKS(100));
  sys_init_ok = 1;
  
  LOGI("==== System Initialized Successfully ====\n");
}

void loop()
{
  menu_change();
  eff_change();
  state_menu[current_menu]();
}

/****************************************************************************************/
/***************************** RTOS Task Functions *************************************/

// 系统定时器任务：处理系统计数和按键扫描
void vTask_SystemTick(void *pvParameters)
{
  (void) pvParameters;
  TickType_t xLastWakeTime = xTaskGetTickCount();
  const TickType_t xFrequency = pdMS_TO_TICKS(1000 / SYS_FREQ);  // 根据SYS_FREQ设置周期

  while (1)
  {
    vTaskDelayUntil(&xLastWakeTime, xFrequency);

    sys_cnt++;
    time_offset++;
    temp_comp_cnt++;
    get_net_time_cnt++;
    get_weather_cnt++;

    // 按键处理
    if (key_press_trigger == 1)
    {
      key_press_cnt--;
      if (key_press_cnt == 0)
      {
        if (digitalRead(PIN_MENU_KEY) == 1)
        {
          current_menu++;
          if (current_menu >= MENU_COUNT)
            current_menu -= MENU_COUNT;
        }
        else if (current_menu == MENU_EFFECT)
        {
          if (digitalRead(PIN_EFF_ADD_KEY) == 1)
          {
            current_eff++;
            if (current_eff >= EFF_COUNT)
              current_eff = EFF_REAL_TIME;
          }
          else if (digitalRead(PIN_EFF_SUB_KEY) == 1)
          {
            current_eff--;
            if (current_eff <= EFF_WIFI_CONNECT)
              current_eff = EFF_COUNT - 1;
          }
        }
        else
        {
          menu_makesure = 1;
          if (digitalRead(PIN_EFF_ADD_KEY) == 1)
            set_makesure++;
          else if (digitalRead(PIN_EFF_SUB_KEY) == 1)
            set_makesure--;
        }

        key_press_trigger = 0;
        key_press_cnt = SYS_FREQ >> 5;
      }
    }
  }
}

// 显示更新任务：处理菜单和效果变化
// void vTask_DisplayUpdate(void *pvParameters)
// {
//   (void) pvParameters;
//   while (1)
//   {
//     // 高频率执行，让效果函数内部自己根据sys_cnt来控制动画帧更新
//     menu_change();
//     eff_change();
//     state_menu[current_menu]();
//     vTaskDelay(pdMS_TO_TICKS(1));  // 给其他任务留出时间，但保持高频率
//   }
// }

// FFT采样任务：在后台持续采样，不阻塞显示更新
void vTask_FFTSampling(void *pvParameters)
{
  (void) pvParameters;
  TickType_t xLastWakeTime = xTaskGetTickCount();
  const TickType_t xFrequency = pdMS_TO_TICKS(33);  // 30fps，约33ms周期

  while (1)
  {
    vTaskDelayUntil(&xLastWakeTime, xFrequency);

    // 只有在FFT效果下才需要采样
    if (current_menu == MENU_EFFECT && current_eff == EFF_ADC_FFT)
    {
      // 执行FFT采样（这部分原本在eff_adc_fft中，现在移到单独的任务）
      u32 microseconds = micros();
      u16 samplingFrequency = 1000;  // 与adc_fft.cpp中的设置保持一致
      u32 sampling_period_us = round(1000000 * (1.0 / samplingFrequency));
      
      // 导入FFT所需的全局变量（在adc_fft.cpp中定义）
      extern double fftReal[ADC_SAMPLES];
      extern double fftImag[ADC_SAMPLES];
      extern ArduinoFFT<double> FFT;

      for (int i = 0; i < ADC_SAMPLES; i++)
      {
        fftReal[i] = analogRead(PIN_ADC_CHANNEL);
        fftImag[i] = 0;
        while (micros() - microseconds < sampling_period_us);
        microseconds += sampling_period_us;
      }

      // FFT运算
      FFT.windowing(FFT_WIN_TYP_HAMMING, FFT_FORWARD);
      FFT.compute(FFT_FORWARD);
      FFT.complexToMagnitude();
    }
  }
}

void vTask_MqttHeartBeat(void *pvParameters)
{
  while (1)
  {
    if (WiFi.isConnected())
    {
      WiFiClient client;
      client.connect("192.168.100.1", 80);
      delay(100);
      client.stop();

      if (!mqttClient.connected())
      {
        LOGW("MQTT not connected, trying to reconnect...\n");
        mqttClient.connect();
      }
      else
        mqttClient.publish("led32x8/heartbeat", 0, false, "alive");
    }

    vTaskDelay(pdMS_TO_TICKS(60000));
  }
}

/****************************************************************************************/
/******************************* Menu Functions ***************************************/

void menu_change()
{
  static s8 current_menu_pre = current_menu;

  if (current_menu_pre != current_menu)
  {
    led_clear();
    sys_cnt = 0;
    set_makesure = 0;
    menu_makesure = 0;
    sys_mode_change_init = 0;

    if (current_menu == MENU_BRIGHTNESS)
    {
      led_show_pattern(leds_data, &pattern_set, 3, 0);
      led_show_pattern(leds_data, &pattern_brightness, 18, 0);
      led_refresh();
    }
    else if (current_menu == MENU_WIFI_CONFIG)
    {
      led_show_pattern(leds_data, &pattern_set, 3, 0);
      led_show_pattern(leds_data, &pattren_wifi_log, 16, 0);
      led_refresh();
    }

    // 如果打开了wifit AP模式，则关闭Wifi
    if (current_menu_pre == MENU_WIFI_CONFIG && user_wifi_config_flag == 1)
    {
      user_wifi_config_flag = 0;
      WiFi.softAPdisconnect(true);
    }

    current_menu_pre = current_menu;
  }
}

void eff_change()
{
  static s8 current_eff_pre = current_eff;

  if (current_eff_pre != current_eff)
  {
    led_clear();
    sys_cnt = 0;
    sys_mode_change_init = 0;
    current_eff_pre = current_eff;
    LOGI("current_menu: %d, current_eff: %d\n", current_menu, current_eff);
  }
}

void menu_effect()
{
  state_eff[current_eff]();
}

void menu_brightness()
{
  if (menu_makesure == 1 && set_makesure != 0)
  {
    if (set_makesure > 0)
      save_data.brightness += 5;
    else
      save_data.brightness -= 5;

    set_makesure = 0;
    temp_comp_cnt = 0; // 温度变化时开始曲线
    save_data.brightness = constrain(save_data.brightness, 5, 90);
    FastLED.setBrightness(save_data.brightness);
    preferences.putUChar("brightness", save_data.brightness);

    led_clear();
    led_draw_line(leds_data, 14, 3, 14 + save_data.brightness / 5, 5, 0xffffff);
    led_show_pattern(leds_data, &pattern_brightness, 3, 0);
    led_refresh();
  }
}

void menu_wifi_connect()
{
  if ((menu_makesure == 1 && set_makesure != 0) || user_wifi_config_flag == 1)
  {
    if (user_wifi_config_flag == 0) // 第一次进入初始化
    {
      sys_cnt = 0;
      set_makesure = 0;
      menu_makesure = 0;
      get_weather_cnt = GET_WEATHER_CNT_LIMIT;
    }

    // wifi 图标闪烁
    if (sys_interval(500))
    {
      led_clear();
      led_refresh();
    }
    else if (sys_interval(500, 200))
    {
      led_show_pattern(leds_data, &pattren_wifi_log, 10, 0);
      led_refresh();
    }

    // WiFi 配置
    wifi_config_ap();
  }
}

void IRAM_ATTR key_press_isr()
{
  if (!sys_init_ok)
    return;
  key_press_trigger = 1;
}

bool sys_interval(u16 cycle_ms, u16 ofs_ms)
{
  return ((sys_cnt * 1000) % (SYS_FREQ * cycle_ms) == ofs_ms * 1000);
}

u32 int2rgb(u32 value)
{
  if (value > 0xffffff)
    value %= 0xffffff;

  double hue = (double)value / 16777215.0;
  double saturation = 1.0;
  double brightness = 1.0;

  // HSV to RGB conversion
  double c = brightness * saturation;
  double x = c * (1 - fabs(fmod(hue * 6, 2) - 1));
  double m = brightness - c;

  double red, green, blue;
  if (hue < 1.0 / 6.0)
  {
    red = c;
    green = x;
    blue = 0;
  }
  else if (hue < 2.0 / 6.0)
  {
    red = x;
    green = c;
    blue = 0;
  }
  else if (hue < 3.0 / 6.0)
  {
    red = 0;
    green = c;
    blue = x;
  }
  else if (hue < 4.0 / 6.0)
  {
    red = 0;
    green = x;
    blue = c;
  }
  else if (hue < 5.0 / 6.0)
  {
    red = x;
    green = 0;
    blue = c;
  }
  else
  {
    red = c;
    green = 0;
    blue = x;
  }

  return (u32)((red + m) * 255) << 16 | (u32)((green + m) * 255) << 8 | (u32)((blue + m) * 255);
}

// 当升级开始时，打印日志
void update_started()
{
  LOGI("CALLBACK:  HTTP update process started\n");
}

// 当升级结束时，打印日志
void update_finished()
{
  for (u8 i = 0; i < 4; i++)
  {
    if (i & 1)
      led_show_pattern(leds_data, &pattern_download_ok, 0, 0);
    else
      led_clear();

    led_refresh();
    delay(500);
  }
  LOGI("CALLBACK:  HTTP update process finished\n");
}

// 当升级中，打印日志
void update_progress(int cur, int total)
{
  static u8 step = 0;
  if (sys_cnt > 140)
  {
    sys_cnt = 0;
    if (step == 0)
    {
      led_clear();
      led_show_pattern(leds_data, &pattern_download, 5, 0);
      step = 1;
    }
    sprintf(led_show_text, "%.0f%%", cur * 100.0 / total);
    led_show_char(leds_data, 16, 1, led_show_text, LED_SZIE_45, 0xff007f);
    pattern_move(5, 0, 12, 8, MOVE_DOWN, 1);
    led_refresh();
  }
  // LOGI("CALLBACK:  HTTP update process at %d of %d bytes[%.1f%%]...\n", cur, total, cur * 100.0 / total);
}

// 当升级失败时，打印日志
void update_error(int err)
{
  LOGI("CALLBACK:  HTTP update fatal error code %d\n", err);
}

t_httpUpdate_return ota_update()
{
  LOGI("update start...\n");
  WiFiClient UpdateClient;

  httpUpdate.onStart(update_started);     // 当升级开始时
  httpUpdate.onEnd(update_finished);      // 当升级结束时
  httpUpdate.onProgress(update_progress); // 当升级中
  httpUpdate.onError(update_error);       // 当升级失败时

  t_httpUpdate_return ret = httpUpdate.update(UpdateClient, lur_update_fw);

  return ret;
}

u8 ota_update_check()
{
  JsonDocument doc;
  if (http_client(lur_update_check, &doc) != 0)
    return 1;

  u32 code = doc["code"];
  LOGI("fw update code: %d\n", code);
  if (code == 5723007)
  {
    const char *tag = doc["data"]["tag"];
    String ota_fw_ver = String(tag);
    LOGI("Get fw version success, old: %s, new: %s\n", save_data.fw_version.c_str(), ota_fw_ver.c_str());
    if (ota_fw_ver != save_data.fw_version)
    {
      preferences.putString("fw_version", ota_fw_ver);
      ota_update();
    }
  }
  else
  {
    LOGE("Get fw version fail.\n");
    return 2;
  }
  return 0;
}

u8 http_client(const char *url, JsonDocument *doc)
{
  int res = 0;
  HTTPClient http;

  http.begin(url);
  int httpCode = http.GET();

  if (httpCode > 0)
  {
    String payload = http.getString();
    DeserializationError error = deserializeJson(*doc, payload);

    if (error)
    {
      // led_clear();
      // sprintf(led_show_text, "1%d", (u8)error.code());
      // led_show_char(leds_data, 1, 1, led_show_text, LED_SZIE_45, 0xff007f);
      // led_refresh();
      // while (1);
      res = 2;
    }
  }
  else
    res = 1;

  http.end();

  return res;
}
