#include "HTTPClient.h"
#include "ArduinoJson.h"

#include "main.h"
#include "font.h"
#include "wifi_operation.h"
#include "real_time.h"
#include "led_func.h"
#include "api_id.h"


hw_timer_t *real_time_timer = NULL; // 获取网络时间cnt
time_t DRAM_ATTR time_base = 0;
time_t DRAM_ATTR time_offset = 0;
u32 get_net_time_cnt = GET_NET_TIME_CNT_LIMIT;


u32 real_time_color();

void eff_real_time()
{
  if (sys_interval(200))
  {
    sys_cnt = 0;
    led_clear();
    get_net_time();

    time_t real_t;
    struct tm *p_time;

    real_t = time_base + time_offset / SYS_FREQ;
    p_time = localtime(&real_t);
    strftime(led_show_text, sizeof(led_show_text), "%H:%M:%S", p_time);
    led_show_char(leds_data, 2, 1, led_show_text, LED_SZIE_45, int2rgb(real_time_color()));

    led_refresh();
  }
}

void get_net_time()
{
  if (get_net_time_cnt >= GET_NET_TIME_CNT_LIMIT)
  {
    WifiStateTypeDef res = wifi_connect();
    if (res == WIFI_CONNECTED)
    {
      get_net_time_cnt = 0;
      LOGI("get network time...\n");
      if (!http_time())
      {
        time_offset = 0;
        LOGI("get network time ok!\n");
      }
      wifi_disconnect();
    }

    else if (res == WIFI_CONNECT_FAILED)
    {
      get_net_time_cnt = 0;
      LOGE("get network time ng!\n");
    }
  }

  if (get_net_time_cnt % EEPROM_COLOR_OFS_LIMIT == 0)
  {
    if (preferences.putUInt("time_color_ofs", real_time_color()))
      LOGI("save time_offset ok\n");
    else
      LOGE("save time_offset ng\n");
  }
}


u32 real_time_color()
{
  u32 tmp = time_offset / SYS_FREQ * 194 + save_data.time_color_ofs;
  tmp %= 0xffffff;
  return tmp;
}

u8 http_time()
{
  u8 res = 0;
  JsonDocument doc;

  if (http_client(lur_time, &doc) == 0)
  {
    char ss[10];
    const char *s = doc["data"]["t"];
    for (u8 i = 0; i < 10; i++)
    {
      ss[i] = s[i];
    }
    time_base = atoi(ss); //+ 8 * 60 * 60; // 中国GMT+8
  }

  else
    res = 1;

  return res;
}
