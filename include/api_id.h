#ifndef __API_ID_H
#define __API_ID_H

/****************************************************************************************/
/****************************************************************************************/
#include "Wstring.h"

/****************************************************************************************/
/****************************************************************************************/
const char api_id[] = "59c271adfce4a653f2629d54de1ac514";

const char lur_time[] = "https://acs.m.taobao.com/gw/mtop.common.getTimestamp/";
const char lur_weather_lives[] = "https://restapi.amap.com/v3/weather/weatherInfo?city=%s&key=%s";
const char lur_weather_forecast[] = "https://restapi.amap.com/v3/weather/weatherInfo?city=闵行&key=&extensions=all";

// OTA更新URL
const char lur_update_fw[] = "http://bin.bemfa.com/b/3BcYWFhNjdjOTIzZGI2NGM1ODk4NDBmYWQ2MzBiMjg2MGE=led32x8.bin";
const char lur_update_check[] = "https://api.bemfa.com/api/device/v1/bin/?uid=aaa67c923db64c589840fad630b2860a&topic=led32x8&type=3";

// WiFi
#if 1
#define AP_SSID "LED_32x8"
#define AP_PASS "123456789"
#else
#endif

/****************************************************************************************/
/****************************************************************************************/
#endif // !__API_ID_H