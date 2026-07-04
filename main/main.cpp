/*
 * SPDX-FileCopyrightText: 2010-2022 Espressif Systems (Shanghai) CO LTD
 *
 * SPDX-License-Identifier: CC0-1.0
 */

#include "driver/gpio.h"
#include "esp_log.h"
#include "esp_system.h"
#include "freertos/FreeRTOS.h"
#include "sdkconfig.h"
#include "soc/gpio_num.h"
#include <chrono>
#include <esp_pthread.h>
#include <freertos/task.h>
#include <inttypes.h>
#include <sstream>
#include <stdint.h>
#include <stdio.h>
#include <thread>
#define ONBOARD_LED GPIO_NUM_2

// initial status
static uint32_t g_led_state{0};
static const char *ESP_LOG_TAG = "TEST";

void blinking_led_thread() {
  constexpr static auto sleep_time = std::chrono::seconds{1};

  std::stringstream ss;
  ss << ESP_LOG_TAG << "::" << pcTaskGetName(nullptr);
  ESP_LOGI(ss.str().c_str(), "Started pthread...");

  while (true) {
    uint32_t new_led_state = g_led_state == 0 ? 1 : 0;
    g_led_state = new_led_state;
    gpio_set_level(ONBOARD_LED, g_led_state);

    std::this_thread::sleep_for(sleep_time);
  }
}

void setup() {

  if (gpio_set_direction(ONBOARD_LED, GPIO_MODE_OUTPUT)) {
    ESP_LOGE(ESP_LOG_TAG, "Cannot set LED to output");
    esp_restart();
    return;
  }
  if (gpio_set_level(ONBOARD_LED, 0))
    g_led_state = 0;
}

extern "C" void app_main(void) {
  setup();

  auto cfg = esp_pthread_get_default_config();
  esp_pthread_set_cfg(&cfg);
  cfg.thread_name = "LedBlink";
  std::thread led_blink_pthread(blinking_led_thread);

  while (true) {
    ESP_LOGI(ESP_LOG_TAG, "TICK FROM MAIN THREAD");
    // apparently mixing std::thread::sleep_for with vTaskDelay works, needs
    // testing on consequences though
    vTaskDelay(1000 / portTICK_PERIOD_MS);
  }
  fflush(stdout);
  esp_restart();
}
