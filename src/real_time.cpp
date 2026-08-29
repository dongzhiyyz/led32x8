#include "HTTPClient.h"
#include "ArduinoJson.h"

#include "main.h"
#include "font.h"
#include "wifi_operation.h"
#include "real_time.h"
#include "led_func.h"
#include "api_id.h"

u32 real_time_color();

void eff_real_time()
{
  if (sys_interval(200))
  {
    sys_cnt = 0;
    led_clear();

    time_t now;
    struct tm timeinfo;
    time(&now);
    localtime_r(&now, &timeinfo);

    strftime(led_show_text, sizeof(led_show_text), "%H:%M:%S", &timeinfo);
    led_show_char(leds_data, 2, 1, led_show_text, LED_SZIE_45, int2rgb(real_time_color()));

    led_refresh();
  }
}

u32 real_time_color()
{
  time_t now;
  time(&now);
  u32 tmp = now * 194 + save_data.time_color_ofs;
  tmp %= 0xffffff;
  return tmp;
}
