#include "main.h"

#include "api_id.h"
#include "adc_fft.h"
#include "weather.h"
#include "temp_hum.h"
#include "wifi_operation.h"
#include "real_time.h"
#include "led_func.h"
#include "mqtt.h"

void eff_start_logo()
{
  u8 en = 0;
  static u8 col = 0;
  static u8 pattern_col = 2;

  if (!sys_mode_change_init)
  {
    sys_cnt = 0;
    sys_mode_change_init = 1;
    led_show_pattern(leds_data, &pattern_loading_logo);
    led_refresh();
  }

  else if (sys_mode_change_init == 1)
  {
    if (sys_interval(800))
    {
      en = 1;
      pattern_move(&pattern_pacman1, 0, 0, pattern_col);
    }
    else if (sys_interval(800, 400))
    {
      en = 1;
      pattern_move(&pattern_pacman2, 0, 0, pattern_col);
    }
    if (en)
    {
      led_refresh();
      // LOGI("pattern_col: %d\n", pattern_col);
      pattern_col += 3;
    }
    if (pattern_col > pattern_pacman1.col)
    {
      sys_mode_change_init = 2;
      sys_cnt = 0;
    }
  }

  else
  {
    if (sys_interval(800))
    {
      en = 1;
      led_show_pattern(leds_data, &pattern_pacman2, col, 0);
    }
    else if (sys_interval(800, 400))
    {
      en = 1;
      led_show_pattern(leds_data, &pattern_pacman1, col, 0);
    }
    if (en)
    {
      if (col)
        led_clear(0, 0, col - 1, 7);
      led_refresh();
      // LOGI("col: %d\n", col);
      col += 3;
    }
    if (col >= LED_COL)
      current_eff++;
  }
}

void eff_rain()
{
  if (sys_interval(100))
  {
    pattern_move(0, 0, LED_COL - 1, 7, MOVE_DOWN);
    for (u8 i = 0; i < 10; i++)
    {
      leds_data[random(0, LED_COL)][LED_ROW - 1] = int2rgb(random(10, 0xffffff));
    }
    led_refresh();
  }
}

void led_refresh(u8 refresh)
{
  if (!refresh)
    return;

  u16 led_cnt = LED_NUM;
  for (u16 i = 0; i < LED_COL; i++)
  {
    for (u16 j = 0; j < LED_ROW; j++)
    {
      // if (i & 0x1)
      // {
      //   if (LED_ROTATION)
      //     leds[LED_NUM - 1 - led_cnt] = leds_data[i][LED_ROW - 1 - j];
      //   else
      //     leds[led_cnt] = leds_data[i][j];
      // }
      // else
      // {
      //   if (LED_ROTATION)
      //     leds[LED_NUM - 1 - led_cnt] = leds_data[i][j];
      //   else
      //     leds[led_cnt] = leds_data[i][LED_ROW - 1 - j];
      // }
      led_cnt--;
      if (display_switch)
        leds[led_cnt] = leds_data[i][j];
      else
        leds[led_cnt] = 0;
    }
  }
  FastLED.show();
}

void led_clear(u8 x0, u8 y0, u8 x1, u8 y1)
{
  for (u8 i = x0; i <= x1; i++)
  {
    for (u8 j = y0; j <= y1; j++)
    {
      leds_data[i][j] = 0;
    }
  }
  // led_refresh();
}

/*
start (x0, y0)
end   (x1, y1)
*/
void pattern_move(u8 x0, u8 y0, u8 x1, u8 y1, MoveDirTypeDef dir, u8 loop)
{
  u32 buf[max(LED_ROW, LED_COL)];

  x0 = constrain(x0, 0, LED_COL - 1);
  x1 = constrain(x1, x0, LED_COL - 1);
  y0 = constrain(y0, 0, LED_ROW - 1);
  y1 = constrain(y1, y0, LED_ROW - 1);

  switch (dir)
  {
  case MOVE_UP:
  {
    if (y1 - y0 == 0)
      return;

    if (loop)
    {
      for (u8 i = x0; i <= x1; i++)
      {
        buf[i] = leds_data[i][y1];
      }
    }
    for (u8 i = x0; i <= x1; i++)
    {
      for (u8 j = y1; j > y0; j--)
      {
        leds_data[i][j] = leds_data[i][j - 1];
      }
    }
    for (u8 i = x0; i <= x1; i++)
    {
      leds_data[i][y0] = loop ? buf[i] : 0;
    }

    break;
  }

  case MOVE_DOWN:
  {
    if (y1 - y0 == 0)
      return;

    if (loop)
    {
      for (u8 i = x0; i <= x1; i++)
      {
        buf[i] = leds_data[i][y0];
      }
    }
    for (u8 i = x0; i <= x1; i++)
    {
      for (u8 j = y0; j < y1; j++)
      {
        leds_data[i][j] = leds_data[i][j + 1];
      }
    }
    for (u8 i = x0; i <= x1; i++)
    {
      leds_data[i][y1] = loop ? buf[i] : 0;
    }

    break;
  }

  case MOVE_RIGHT:
  {
    if (x1 - x0 == 0)
      return;

    if (loop)
    {
      for (u8 i = y0; i <= y1; i++)
      {
        buf[i] = leds_data[x1][i];
      }
    }
    for (u8 i = x1; i > x0; i--)
    {
      for (u8 j = y0; j <= y1; j++)
      {
        leds_data[i][j] = leds_data[i - 1][j];
      }
    }
    for (u8 i = y0; i <= y1; i++)
    {
      leds_data[x0][i] = loop ? buf[i] : 0;
    }

    break;
  }

  case MOVE_LEFT:
  {
    if (x1 - x0 == 0)
      return;

    if (loop)
    {
      for (u8 i = y0; i <= y1; i++)
      {
        buf[i] = leds_data[x0][i];
      }
    }
    for (u8 i = x0; i < x1; i++)
    {
      for (u8 j = y0; j <= y1; j++)
      {
        leds_data[i][j] = leds_data[i + 1][j];
      }
    }
    for (u8 i = y0; i <= y1; i++)
    {
      leds_data[x1][i] = loop ? buf[i] : 0;
    }

    break;
  }

  default:
    break;
  }
}

void pattern_move(const pattern *src, u8 x, u8 y, u8 pattern_col)
{
  u16 idx;
  u8 row = _min(src->row + y, LED_ROW);
  pattern_col = _min(pattern_col, src->col);

  idx = (src->col - pattern_col) * src->row;
  for (u8 i = x; i < pattern_col + x; i++)
  {
    for (u8 j = y; j < row; j++)
    {
      leds_data[i][j] = src->dat[idx];
      idx++;
    }
  }
}

void led_draw_line(u32 (*leds)[8], u8 x1, u8 y1, u8 x2, u8 y2, u32 fc)
{
  for (u8 i = x1; i < x2; i++)
  {
    for (u8 j = y1; j < y2; j++)
    {
      leds[i][j] = fc;
    }
  }
}