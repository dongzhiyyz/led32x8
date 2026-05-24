#include "main.h"
#include "wifi_operation.h"
#include "real_time.h"
#include "led_func.h"
#include "weather.h"

/*******************************************************************************************/

typedef void (*WeatherRun)(); // 定义一个指向无参数无返回值的函数的函数指针类型

void get_weather();
u8 check_weather(const char *target, const char *src[], u8 src_len);

void weather_idle();
void weather_sun();
void weather_cloudy();
void weather_cloud();
void weather_light_rain();
void weather_rainstorm();
void weather_snow();
void weather_fog();
void weather_haze();

/*******************************************************************************************/

u32 get_weather_cnt = GET_WEATHER_CNT_LIMIT;
u8 refresh = 0;
WeatherRun weather_run = nullptr; // 声明一个函数指针变量

/*******************************************************************************************/

static const char *cc_sun[] = {"晴"};
static const char *cc_cloudy[] = {"阴"};
static const char *cc_cloud[] = {"多云", "少云", "晴间多云"};
static const char *cc_light_rain[] = {"毛毛雨/细雨", "雨", "小雨", "中雨", "大雨", "阵雨", "强阵雨", "冻雨", "小到中雨", "中到大雨"};
static const char *cc_rainstorm[] = {"暴雨", "大暴雨", "特大暴雨", "大到暴雨", "暴雨到大暴雨", "大暴雨到特大暴雨"};
static const char *cc_snow[] = {"雪", "小雪", "中雪", "大雪", "暴雪", "雨夹雪", "雨雪天气", "阵雨夹雪", "阵雪", "小到中雪", "中到大雪", "大到暴雪"};
static const char *cc_fog[] = {"薄雾", "雾", "浓雾", "强浓雾", "大雾", "特强浓雾"};
static const char *cc_haze[] = {"霾", "扬沙", "浮尘", "沙尘暴", "强沙尘暴", "中度霾", "重度霾", "严重霾"};

/*******************************************************************************************/

/**
 * 时间天气主函数
 * 每2小时更新一次天气
 *
 */
void eff_time_weather()
{
  refresh = 0;
  if (sys_interval(100))
  {
    time_t real_t, tmp;
    struct tm *p_time;

    refresh = 1;
    tmp = time_offset / SYS_FREQ;
    real_t = time_base + tmp;
    p_time = localtime(&real_t);
    strftime(led_show_text, sizeof(led_show_text), "%H:%M", p_time);
    led_show_char(leds_data, 13, 1, led_show_text, LED_SZIE_45, int2rgb(real_time_color()));

    static u8 cnt = 0;
    static u8 blink = 0;

    cnt++;
    if (cnt >= 5) // 10Hz * 1s = 10次
    {
      cnt = 0;
      blink = !blink;
    }

    if (blink)
    {
      for (u8 i = 0; i < LED_ROW; i++)
        leds_data[21][i] = 0;
    }
  }

  if (weather_run)
    weather_run();
  led_refresh(refresh);

  if (get_weather_cnt > GET_WEATHER_CNT_LIMIT)
  {
    WifiStateTypeDef res = wifi_connect();
    if (res == WIFI_CONNECTED)
    {
      get_weather_cnt = 0;
      get_weather();
      wifi_disconnect();
    }

    else if (res == WIFI_CONNECT_FAILED)
    {
      get_weather_cnt = 0;
      wifi_disconnect();
      // LOGW("get network time ng!\n");
    }
  }
}

u8 check_weather(const char *target, const char *src[], u8 src_len)
{
  if (target == NULL)
    return 0;

  for (u8 i = 0; i < src_len; i++)
  {
    if (strcmp(src[i], target) == 0)
    {
      return 1;
    }
  }
  return 0;
}

void get_weather()
{
  char tmp[200];
  JsonDocument doc;
  const char *adcode;

  sprintf(tmp, "https://restapi.amap.com/v3/geocode/regeo?location=%s,%s&key=%s", save_data.longitude.c_str(), save_data.latitude.c_str(), api_id);
  if (http_client(tmp, &doc) == 0)
  {
    adcode = doc["regeocode"]["addressComponent"]["adcode"];
  }
  else
  {
    weather_haze();
    led_refresh();
    delay(500);
    return;
  }

  sys_mode_change_init = 0;
  sprintf(tmp, lur_weather_lives, adcode, api_id);
  if (http_client(tmp, &doc) == 0)
  {
    const char *code = doc["infocode"];
    if (atoi(code) == 10000) // 10000请求成功
    {
      const char *count = doc["count"];
      if (atoi(count) > 0)
      {
        const char *now_text = doc["lives"][0]["weather"];

        if (check_weather(now_text, SIZEOF(cc_sun)))
          weather_run = weather_sun;
        else if (check_weather(now_text, SIZEOF(cc_cloudy)))
          weather_run = weather_cloudy;
        else if (check_weather(now_text, SIZEOF(cc_cloud)))
          weather_run = weather_cloud;
        else if (check_weather(now_text, SIZEOF(cc_light_rain)))
          weather_run = weather_light_rain;
        else if (check_weather(now_text, SIZEOF(cc_rainstorm)))
          weather_run = weather_rainstorm;
        else if (check_weather(now_text, SIZEOF(cc_snow)))
          weather_run = weather_snow;
        else if (check_weather(now_text, SIZEOF(cc_fog)))
          weather_run = weather_fog;
        else if (check_weather(now_text, SIZEOF(cc_haze)))
          weather_run = weather_haze;
        else
          weather_run = weather_idle;
      }
      else
      {
          weather_run = nullptr;
      }
    }
    else
    {
      weather_run = weather_idle;
      LOGW("get weather Ng.code=%s\n", code);
    }
  }
  else
  {
    // weather_run = weather_cloud;
  }
}

/**
 * 通用处理
 */
static void common(u8 &move_cnt)
{
  sys_cnt = 0;
  refresh = 1;
  move_cnt = 1;
  led_clear(2, 0, 9, 7);
  sys_mode_change_init = 1;
}

/**
 * 天气获取失败，显示动画
 */
void weather_idle()
{
  static u8 move_cnt = 0;

  if (sys_mode_change_init == 0)
  {
    common(move_cnt);
    led_show_pattern(leds_data, &pattern_weather_idle, 2);
  }
  else if (sys_interval(300))
  {
    refresh = 1;
    pattern_move(2, 0, 9, 7, MOVE_DOWN, 1);
  }
}

/**
 *
 */
void weather_sun()
{
  static u8 move_cnt = 0;

  if (sys_mode_change_init == 0 || move_cnt == 0)
  {
    common(move_cnt);
    led_show_pattern(leds_data, &pattern_weather_sun, 2);
  }
}

/**
 *
 */
void weather_cloudy()
{
  static u8 move_cnt = 0;

  if (sys_mode_change_init == 0 || move_cnt == 0)
  {
    common(move_cnt);
    led_show_pattern(leds_data, &pattern_weather_cloudy, 2);
  }
}

/**
 * 多云
 */
void weather_cloud()
{
  static u8 move_cnt = 0;

  if (sys_mode_change_init == 0 || move_cnt == 0)
  {
    common(move_cnt);
    led_show_pattern(leds_data, &pattern_weather_cloud, 2);
  }

  else if (range(0, move_cnt, 8) && sys_interval(200))
  {
    move_cnt++;
    refresh = 1;
    pattern_move(2, 0, 9, 7, MOVE_LEFT, 1);
  }

  else if (range(8, move_cnt, 12))
  {
    if (sys_interval(1400))
    {
      move_cnt++;
      refresh = 1;
      pattern_move(2, 0, 9, 7, MOVE_LEFT, 1);
    }
    else if (sys_interval(1400, 700))
    {
      refresh = 1;
      pattern_move(2, 0, 9, 7, MOVE_RIGHT, 1);
    }
  }

  else if (move_cnt > 12)
    move_cnt = 0;
}

/**
 * 雨
 */
void weather_light_rain()
{
  static u8 move_cnt = 0;

  if (sys_mode_change_init == 0 || move_cnt == 0)
  {
    common(move_cnt);
    led_show_pattern(leds_data, &pattern_weather_rain, 2);
  }

  else if (range(0, move_cnt, 8) && sys_interval(200))
  {
    if (move_cnt == 1)
      for (u8 i = 2; i < 10; i++)
        for (u8 j = 0; j < 3; j++)
          leds_data[i][j] = 0;

    move_cnt++;
    refresh = 1;
    pattern_move(2, 0, 9, 7, MOVE_UP, 1);

    if (move_cnt > 8)
      led_show_pattern(leds_data, &pattern_weather_rain, 2);
  }

  else if (range(8, move_cnt, 20) && sys_interval(300))
  {
    move_cnt++;
    refresh = 1;
    pattern_move(2, 0, 9, 2, MOVE_DOWN, 1);
  }

  else if (move_cnt > 20)
    move_cnt = 0;
}

/**
 *
 */
void weather_rainstorm()
{
  static u8 move_cnt = 0;

  if (sys_mode_change_init == 0 || move_cnt == 0)
  {
    common(move_cnt);
    led_show_pattern(leds_data, &pattern_weather_rainstorm, 2);
  }
}

/**
 *
 */
void weather_snow()
{
  static u8 move_cnt = 0;

  if (sys_mode_change_init == 0 || move_cnt == 0)
  {
    common(move_cnt);
    led_show_pattern(leds_data, &pattern_weather_snow, 2);
  }
}

/**
 *
 */
void weather_fog()
{
  static u8 move_cnt = 0;

  if (sys_mode_change_init == 0 || move_cnt == 0)
  {
    common(move_cnt);
    led_show_pattern(leds_data, &pattern_weather_fog, 2);
  }
}

/**
 *
 */
void weather_haze()
{
  static u8 move_cnt = 0;

  if (sys_mode_change_init == 0 || move_cnt == 0)
  {
    common(move_cnt);
    led_show_pattern(leds_data, &pattern_weather_haze, 2);
  }
}
