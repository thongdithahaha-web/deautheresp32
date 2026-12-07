// include/config.h
#pragma once

#include <stddef.h>
#include <stdint.h>
#include <freertos/FreeRTOS.h>

// Target: ESP32-WROOM-32 (D0WDQ6), 520KB SRAM
// Core pinning: Core 0 = WiFi/Sniffer/Attack, Core 1 = WebServer/CLI
static constexpr BaseType_t WIFI_TASK_CORE = 0;
static constexpr BaseType_t UI_TASK_CORE   = 1;

static constexpr uint32_t WIFI_TASK_STACK  = 6144;
static constexpr uint32_t UI_TASK_STACK    = 8192;

// Memory-bounded target tables (static pools prevent heap fragmentation)
static constexpr size_t MAX_APS      = 64;
static constexpr size_t MAX_STATIONS = 96;
static constexpr size_t MAX_SSIDS    = 32;
static constexpr size_t DEAUTHER_MAX_SSID_LEN = 32;

// Timing defaults
static constexpr uint32_t CHANNEL_HOP_MS     = 250;
static constexpr uint32_t SCAN_DURATION_MS   = 8000;
static constexpr uint32_t ATTACK_TICK_MS     = 20;
static constexpr uint8_t  MIN_CHANNEL        = 1;
static constexpr uint8_t  MAX_CHANNEL        = 13;

// Default SoftAP management interface
static constexpr const char* DEFAULT_AP_SSID = "ESP32-Deauther";
static constexpr const char* DEFAULT_AP_PASS = "deauther32";
static constexpr uint8_t     DEFAULT_AP_CHAN = 1;
