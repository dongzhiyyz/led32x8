#include "main.h"

#include "temp_hum.h"
#include "wifi_operation.h"
#include "real_time.h"
#include "led_func.h"
#include "font.h"

AHT20 aht20;
u32 temp_comp_cnt;

void eff_temp_hum()
{
  const float time = SYS_FREQ * 60 * 6; // 10min * Frq
  static u8 show_tmp = 0;
  static u8 brightness_pre = 0;

  if (temp_comp_cnt > time)
  {
    temp_comp_cnt = time;
    brightness_pre = save_data.brightness;
  }

  if (sys_interval(3000))
  {
    sys_cnt = 0;

    // if (aht20.available() == true)
    // {
      led_clear();
      show_tmp = !show_tmp;

      if (show_tmp)
      {
        // 随时间进行曲线温补，到达固定时间后曲线停止
        float temperature = aht20.getTemperature() - 3;//- brightness_pre / 25.0 - (save_data.brightness - brightness_pre) / 25.0 * temp_comp_cnt / time;
        temperature = constrain(temperature, -99, 99);
        led_show_pattern(leds_data, &pattern_temp, 5, 0);
        sprintf(led_show_text, "%.1fC", temperature);
        led_show_char(leds_data, 11, 1, led_show_text, LED_SZIE_45, int2rgb(real_time_color()));
      }
      else
      {
        float humidity = aht20.getHumidity();
        humidity = constrain(humidity, -99, 99);
        led_show_pattern(leds_data, &pattern_humidity, 5, 0);
        sprintf(led_show_text, "%.1f%%", humidity);
        led_show_char(leds_data, 11, 1, led_show_text, LED_SZIE_45, int2rgb(real_time_color()));
      }

      led_refresh();
      // aht20.available();
    // }
  }
}
