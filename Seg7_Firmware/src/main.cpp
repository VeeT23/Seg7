#include <Arduino.h>
#include <Wire.h>
#include <RTClib.h>
#include "display.hpp"
#include "engine.hpp"
#include "router.hpp"
#include "sddb/flash.hpp"

constexpr uint8_t SDA_PIN = 25;
constexpr uint8_t SCL_PIN = 26;
constexpr uint8_t LED_PIN = 33;
constexpr uint8_t SD_CS = 22;

RTC_DS3231 rtc;
Router router;
Display display(500);
Engine engine(rtc);
Flash flash(SD_CS);

void setup()
{
  router.begin_serial(115200);
  router.begin_bluetooth("ESP32");
  delay(200);

  router.println(Router::BroadcastType::STATUS, "Starting controller...");

  if (!flash.begin())
  {
    router.println(Router::BroadcastType::ERROR, "SD card not found!");
  }
  else
  {
    router.println(Router::BroadcastType::STATUS, "SD card ready.");
  }

  display.begin<LED_PIN>();
  router.println(Router::BroadcastType::STATUS, "Display driver ready.");

  if (!Wire.begin(SDA_PIN, SCL_PIN))
  {
    router.println(Router::BroadcastType::ERROR, "I2C bus failed!");
  }
  else
  {
    router.println(Router::BroadcastType::STATUS, "I2C bus ready.");
  }

  if (!rtc.begin())
  {
    router.println(Router::BroadcastType::ERROR, "DS3231 not found!");
  }
  else
  {
    router.println(Router::BroadcastType::STATUS, "DS3231 ready.");
  }

  engine.set_clock(rtc);
}

void loop()
{
  if (router.has_data())
    engine.pump_input(router.get_data());

  engine.update();

  engine.drain_output(router);
}