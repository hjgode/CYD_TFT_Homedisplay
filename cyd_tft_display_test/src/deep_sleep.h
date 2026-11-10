//deep_sleep.h

#ifndef _DEEP_SLEEP_H
#define _DEEP_SLEEP_H

#include <Arduino.h>
#include "WiFi.h"
#include "driver/rtc_io.h"

#define WAKEUP_GPIO              GPIO_NUM_0     // Only RTC IO are allowed - ESP32 Pin example

/// @brief enter ext0 deep sleep with GPIO_NUM_0 (Boot Mode switch) as wakeup source
void enter_deep_sleep(){

  esp_err_t esperr = rtc_gpio_deinit(WAKEUP_GPIO);
  //esperr = esp_wifi_stop();
  WiFi.disconnect(true);
  WiFi.mode(WIFI_OFF);
  esperr = esp_sleep_enable_ext0_wakeup(WAKEUP_GPIO, 0);  //1 = High, 0 = Low
  // Configure pullup/downs via RTCIO to tie wakeup pins to inactive level during deepsleep.
  // EXT0 resides in the same power domain (RTC_PERIPH) as the RTC IO pullup/downs.
  // No need to keep that power domain explicitly, unlike EXT1.
  esperr = rtc_gpio_pulldown_dis(WAKEUP_GPIO);
  esperr = rtc_gpio_pullup_en(WAKEUP_GPIO);
  
  esp_deep_sleep_start();

}

#endif