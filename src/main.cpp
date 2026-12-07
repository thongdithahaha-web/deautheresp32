// src/main.cpp
#include <Arduino.h>
#include <WiFi.h>
#include "config.h"
#include "settings_mgr.h"
#include "targets.h"
#include "wifi_engine.h"
#include "web_server.h"
#include "cli.h"

static void wifiTask(void* param) {
    (void)param;
    for (;;) {
        wifiEngine.loopCore0();
        vTaskDelay(pdMS_TO_TICKS(5));
    }
}

static void uiTask(void* param) {
    (void)param;
    for (;;) {
        webUI.handleClient();
        cli.update();
        vTaskDelay(pdMS_TO_TICKS(5));
    }
}

void setup() {
    Serial.begin(115200);
    delay(200);

    settingsMgr.begin();
    targets.begin();
    wifiEngine.begin();
    webUI.begin();
    cli.begin();

    Serial.print(F("[+] SoftAP IP: "));
    Serial.println(WiFi.softAPIP());

    xTaskCreatePinnedToCore(wifiTask, "wifi_core0", WIFI_TASK_STACK, nullptr, 2, nullptr, WIFI_TASK_CORE);
    xTaskCreatePinnedToCore(uiTask,   "ui_core1",   UI_TASK_STACK,   nullptr, 1, nullptr, UI_TASK_CORE);
}

void loop() {
    // Main Arduino loop idle; work is pinned to Core 0 and Core 1 tasks.
    vTaskDelay(pdMS_TO_TICKS(1000));
}
