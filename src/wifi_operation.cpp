#include "main.h"
#include "WebServer.h"

#include "api_id.h"
#include "font.h"
#include "weather.h"
#include "wifi_operation.h"
#include "led_func.h"
#include "mqtt.h"

// WiFi
WebServer server(80);
u8 save_flag = 0;

void save_user_info()
{
  preferences.putString("ssid", save_data.ssid);
  preferences.putString("pass_word", save_data.pass_word);
  preferences.putString("longitude", save_data.longitude);
  preferences.putString("latitude", save_data.latitude);
  preferences.putString("adcode", save_data.adcode);
}

void WiFiEvent(arduino_event_id_t event)
{
  switch (event)
  {
  case ARDUINO_EVENT_WIFI_STA_START:
    LOGI("WiFi STA started\n");
    break;

  case ARDUINO_EVENT_WIFI_STA_CONNECTED:
    LOGI("WiFi connected to AP\n");
    break;

  case ARDUINO_EVENT_WIFI_STA_GOT_IP:
    LOGI("Got IP: ");
    printf("%s\n", WiFi.localIP().toString().c_str());
    break;

  case ARDUINO_EVENT_WIFI_STA_DISCONNECTED:
    LOGI("WiFi disconnected\n");
    break;

  default:
    break;
  }
}

void eff_wifi_connect()
{
  static u8 step = 0;
  static wl_status_t wifi_res;

  if (step == 0)
  {
    step++;
    sys_cnt = 0;

    IPAddress ip(192, 168, 100, 150);
    IPAddress gw(192, 168, 100, 1);
    IPAddress mask(255, 255, 255, 0);
    IPAddress dns1(192, 168, 100, 1);      // 路由器
    IPAddress dns2(8, 8, 8, 8);            // 备用
    WiFi.onEvent(WiFiEvent);               // 注册 WiFi 事件回调
    WiFi.config(ip, gw, mask, dns1, dns2); // 配置静态 IP，提升连接速度
    WiFi.setSleep(false);                  // 关闭 WiFi 省电模式，提升连接速度

    if (save_data.ssid.length())
      WiFi.begin(save_data.ssid, save_data.pass_word);
    else
      WiFi.begin();
    LOGI("wifi connect start, ssid = %s, pass = %s\n", save_data.ssid.c_str(), save_data.pass_word.c_str());
  }

  else if (step == 1)
  {
    wifi_res = WiFi.status();
    if (wifi_res == WL_CONNECTED)
    {
      sys_cnt = 0;
      step++;
    }
    else if (wifi_res == WL_CONNECT_FAILED)
    {
      sys_cnt = 0;
      step++;
    }
    else
    {
      // show connecting pattern
      if (sys_interval(SYS_INTERVAL_0, 0))
      {
        led_show_pattern(leds_data, &pattern_wifi_connecting3);
        led_refresh();
      }
      else if (sys_interval(SYS_INTERVAL_0, 150))
      {
        led_show_pattern(leds_data, &pattern_wifi_connecting1);
        led_refresh();
      }
      else if (sys_interval(SYS_INTERVAL_0, 300))
      {
        led_show_pattern(leds_data, &pattern_wifi_connecting2);
        led_refresh();
      }
    }

    if (sys_cnt > SYS_FREQ * 10) // time out 10s
    {
      step++;
      sys_cnt = 0;
      wifi_res = WL_CONNECT_FAILED;
      LOGW("wifi connect time out!\n");
      wifi_disconnect();
    }
  }
  else
  {
    if (wifi_res == WL_CONNECTED)
    {
      if (save_flag == 0)
      {
        LOGI("wifi connect success!\n");

        if (log_time_init())
          LOGI("time synced OK\n");
        else
          LOGW("time sync failed, fallback millis()\n");
        
        save_flag = 1;
        save_user_info();
        
        // 初始化Mqtt
        init_mqtt();

        LOGI("save wifi and location info.\n");
      }

      // show ok logo
      if (sys_interval(SYS_INTERVAL_0, 0))
      {
        led_show_pattern(leds_data, &pattern_wifi_connect_ok);
        led_refresh();
      }
      else if (sys_interval(SYS_INTERVAL_0, SYS_INTERVAL_OFS_0))
      {
        led_clear();
        led_refresh();
      }
    }
    else
    {
      // show ng logo
      if (sys_interval(SYS_INTERVAL_0, 0))
      {
        led_show_pattern(leds_data, &pattern_wifi_connect_ng);
        led_refresh();
      }
      else if (sys_interval(SYS_INTERVAL_0, SYS_INTERVAL_OFS_0))
      {
        led_clear();
        led_refresh();
      }
    }

    if (sys_cnt > SYS_FREQ * 1.5) // 1.5s wait
    {
      if (wifi_res == WL_CONNECTED)
      {
        // LOGI("check update...\n");
        // ota_update();
        // get_net_time_cnt = GET_NET_TIME_CNT_LIMIT;
        // ota_update_check();
        current_eff = EFF_REAL_TIME;
      }
      else
        current_eff = EFF_RAIN;

      step = 0;
      sys_init_ok = 1;
      led_clear();
    }
  }
}

void handleRoot()
{
  String html = R"rawliteral(
  <!DOCTYPE html>
  <html>
  <head>
    <meta charset="UTF-8">
    <title>WiFi 配置</title>
    <style>
      body {
        font-family: Arial, sans-serif;
        margin: 0;
        padding: 0;
        display: flex;
        justify-content: center;
        align-items: center;
        height: 100vh;
        background-color: #f0f0f0;
      }

      form {
        background-color: #ffffff;
        padding: 20px;
        border-radius: 10px;
        box-shadow: 0 4px 8px rgba(0, 0, 0, 0.2);
        max-width: 400px;
        width: 100%;
        box-sizing: border-box;
      }

      label {
        display: block;
        margin-bottom: 8px;
        font-weight: bold;
      }

      input[type="text"],
      input[type="password"] {
        width: 100%;
        padding: 10px;
        margin-bottom: 20px;
        border: 1px solid #ccc;
        border-radius: 5px;
        box-sizing: border-box;
      }

      input[type="submit"] {
        width: 100%;
        padding: 10px;
        background-color: #4CAF50;
        border: none;
        border-radius: 5px;
        color: white;
        font-weight: bold;
        cursor: pointer;
        box-sizing: border-box;
      }

      input[type="submit"]:hover {
        background-color: #45a049;
      }
    </style>
    <script>
	
	  // 调用高德 API 的逆地理编码，返回第一个 adcode
    function getDistrictByCoordinates(lng, lat) {
        var apiURL = `https://restapi.amap.com/v3/geocode/regeo?location=${lng},${lat}&key=59c271adfce4a653f2629d54de1ac514`;

        return fetch(apiURL)
            .then(response => response.json())
            .then(data => {
                if (data.status === "1" && data.regeocode) {
                    // 返回逆地理编码的结果，包括区信息
                    return data.regeocode.addressComponent.adcode;
                } else {
                    throw new Error('未找到任何地理编码信息或请求失败');
                }
            })
            .catch(error => {
                console.error('Error:', error);
                // return '请求失败';
            });
    }

    // 提交表单处理函数
    function handleSubmit(event) {
        event.preventDefault();
        
        // 获取地理位置
        if (navigator.geolocation) {
            alert("请确认获取地理定位。");
            navigator.geolocation.getCurrentPosition(showPosition, showError);
        } else {
            alert("浏览器不支持地理定位。");
        }
    }

    // 处理地理位置信息
    function showPosition(position) {
            var ssid = document.getElementById("ssid").value;
            var password = document.getElementById("password").value;
            var lng = position.coords.longitude;
            var lat = position.coords.latitude;
            var adcode = 310115;
            // 使用经纬度调用逆地理编码 API 获取 adcode 信息
            // getDistrictByCoordinates(lng, lat).then(adcode => {
            // 发送位置信息到ESP32
            var xhr = new XMLHttpRequest();
            xhr.open("POST", "/get", true);
            xhr.setRequestHeader("Content-Type", "application/x-www-form-urlencoded");
            xhr.send("ssid=" + encodeURIComponent(ssid) + "&password=" + encodeURIComponent(password) + "&longitude=" + lng + "&latitude=" + lat + "&adcode=" + adcode);

            alert("WiFi凭证和位置信息已发送。正在连接Wifi..." + adcode);

        // }).catch(error => {
        //     alert("获取 adcode 信息失败：" + error.message);
        // });
    }

    // 错误处理
    function showError(error) {
        switch(error.code) {
            case error.PERMISSION_DENIED:
                alert("用户拒绝了地理定位请求。");
                break;
            case error.POSITION_UNAVAILABLE:
                alert("位置信息不可用。");
                break;
            case error.TIMEOUT:
                alert("获取位置信息超时。");
                break;
            case error.UNKNOWN_ERROR:
                alert("发生未知错误。");
                break;
        }
    }

    </script>
  </head>
  <body>
    <form onsubmit="handleSubmit(event)">
      <label for="ssid">SSID:</label><br>
      <input type="text" id="ssid" name="ssid"><br>
      <label for="password">密码:</label><br>
      <input type="password" id="password" name="password"><br>
      <input type="submit" value="保存">
    </form>
  </body>
  </html>
  )rawliteral";

  server.send(200, "text/html", html);
}

void handlePost()
{
  if (server.hasArg("ssid"))
  {
    save_data.ssid = server.arg("ssid");
  }
  if (server.hasArg("password"))
  {
    save_data.pass_word = server.arg("password");
  }
  if (server.hasArg("longitude"))
  {
    save_data.longitude = server.arg("longitude");
    save_data.latitude = server.arg("latitude");
  }  
  if (server.hasArg("adcode"))
  {
    save_data.adcode = server.arg("adcode");
  }

  // Send response to client
  LOGI("SSID: %s, Password: %s\n", save_data.ssid.c_str(), save_data.pass_word.c_str());
  server.send(200, "text/plain", "WiFi凭证和位置信息已保存。正在连接WIFI...");

  // char str[150];
  // sprintf(str, lur_weather_lives, save_data.longitude.c_str(), save_data.latitude.c_str(), api_id);
  // LOGI(str);
  // LOGI("\n");
  
  // 关闭AP
  WiFi.softAPdisconnect(true);

  user_wifi_config_flag = 0;
  current_menu = MENU_EFFECT;
  current_eff = EFF_WIFI_CONNECT;
}

void wifi_config_ap()
{
  if (user_wifi_config_flag == 0)
  {
    save_flag = 0;
    user_wifi_config_flag = 1;

    // 启动AP模式
    WiFi.softAP(AP_SSID, AP_PASS);
    LOGI("Access Point Started, IP address: %s\n", WiFi.softAPIP().toString().c_str());

    // 配置网页处理  
    server.on("/", HTTP_GET, handleRoot);
    server.on("/get", HTTP_POST, handlePost);
    server.begin();

    LOGI("Web server started. Connect to the Access Point and go to http://192.168.4.1/\n");
  }

  else
  {
    server.handleClient();
  }
}

WifiStateTypeDef wifi_connect()
{
  static u8 connecting = 0;

  if (connecting == 0 && WiFi.status() != WL_CONNECTED)
  {
    connecting = 1;
    if (save_data.ssid.length())
      WiFi.begin(save_data.ssid, save_data.pass_word);
    else
      WiFi.begin();
    LOGI("wifi connect start, ssid = %s, pass = %s\n", save_data.ssid.c_str(), save_data.pass_word.c_str());
  }

  else if (WiFi.status() == WL_CONNECTED)
  {
    if (connecting)
      LOGI("wifi connected!\n");
    connecting = 0;
    
    return WIFI_CONNECTED;
  }

  else if (WiFi.status() == WL_CONNECT_FAILED)
  {
    if (connecting)
      LOGW("wifi connect ng!\n");
    connecting = 0;
    return WIFI_CONNECT_FAILED;
  }

  if (connecting)
    return WIFI_CONNECTING;

  return WIFI_IDLE;
}

bool wifi_disconnect()
{
  // bool res = WiFi.disconnect(true);
  // if (res)
  //   LOGI("close wifi ok\n");
  // else
  //   LOGW("close wifi ng\n");

  // return res;
  return 1;
}
