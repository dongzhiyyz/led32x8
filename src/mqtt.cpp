#include "mqtt.h"

u8 display_switch = 1;
AsyncMqttClient mqttClient;

void onMqttConnect(bool sessionPresent)
{
  LOGI("MQTT connected\n");

  mqttClient.publish(
      "homeassistant/switch/led32x8/config",
      1,
      true,
      R"({
        "name": "显示开关",
        "unique_id": "led32x8_display_switch",
        "device": {
          "identifiers": ["led32x8_display_module"],
          "name": "LED 32x8 显示屏",
          "manufacturer": "jason",
          "model": "LED Matrix 32x8",
          "sa": "卧室"
        },
        "command_topic": "led32x8/display/set",
        "state_topic": "led32x8/display/state",
        "payload_on": "ON",
        "payload_off": "OFF",
        "state_on": "ON",
        "state_off": "OFF",
        "optimistic": false,
        "qos": 1,
        "retain": false
      })");

  delay(100); // 确保上一个消息发送完成
  mqttClient.subscribe("led32x8/display/set", 1);
}

void onMqttDisConnect(AsyncMqttClientDisconnectReason reason)
{
  LOGW("MQTT disconnected, reason: %d\n", reason);
}

void onMqttMessage(char *topic,
                   char *payload,
                   AsyncMqttClientMessageProperties properties,
                   size_t len,
                   size_t index,
                   size_t total)
{
  String msg;
  for (size_t i = 0; i < len; i++)
    msg += payload[i];
  LOGI("Received message: topic=%s, payload=%s\n", topic, msg.c_str());

  if (String(topic) == "led32x8/display/set")
  {
    if (msg == "ON")
    {
      LOGI("Turn ON the light\n");
      display_switch = 1;
      mqttClient.publish("led32x8/display/state", 1, true, "ON");
      // ⚠️ 建议：保留标志设为 false，因为状态会频繁变化
      // mqttClient.publish("led32x8/display/state", 1, false, "ON");
    }
    else if (msg == "OFF")
    {
      LOGI("Turn OFF the light\n");
      display_switch = 0;
      mqttClient.publish("led32x8/display/state", 1, true, "OFF");
    }
  }
}

void init_mqtt()
{
  LOGI("init mqtt...\n");
  mqttClient.onConnect(onMqttConnect);
  mqttClient.onDisconnect(onMqttDisConnect);
  mqttClient.onMessage(onMqttMessage);
  mqttClient.setServer("192.168.100.26", 1883);
  mqttClient.setKeepAlive(30);
  mqttClient.setClientId("esp32_led32x8");
  mqttClient.setCredentials("dongzhi", "mqtt13093");

  mqttClient.connect();
}
