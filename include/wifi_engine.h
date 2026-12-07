// include/wifi_engine.h
#pragma once

#include <stdint.h>
#include <stdbool.h>
#include <esp_attr.h>
#include <esp_wifi.h>
#include "types.h"

class WiFiEngine {
public:
    void begin();
    void loopCore0();

    // Scanning
    void startScan(uint32_t duration_ms = SCAN_DURATION_MS);
    void stopScan();
    bool isScanning() const { return scanning_; }

    // Attack control
    void startAttack(AttackMode mode);
    void stopAttack();
    AttackMode getAttackMode() const { return attack_mode_; }

    // Raw 802.11 frame injection
    bool sendDeauthFrame(const uint8_t* bssid, const uint8_t* client, uint8_t reason = 0x07);
    bool sendBeaconFrame(const uint8_t* bssid, const char* ssid, uint8_t channel, bool wpa2 = false);

    // Telemetry
    uint8_t  getCurrentChannel() const { return current_channel_; }
    uint32_t getPacketsSent() const { return packets_sent_; }
    uint32_t getPacketsCaptured() const { return packets_captured_; }
    void     incrementCaptured() { packets_captured_++; }

    void setChannel(uint8_t ch);

private:
    void runDeauthTick();
    void runBeaconTick();

    volatile bool       scanning_         = false;
    volatile AttackMode attack_mode_      = AttackMode::IDLE;
    volatile uint8_t    current_channel_  = MIN_CHANNEL;
    uint32_t            scan_end_ms_      = 0;
    uint32_t            last_hop_ms_      = 0;
    uint32_t            last_attack_ms_   = 0;
    volatile uint32_t   packets_sent_     = 0;
    volatile uint32_t   packets_captured_ = 0;
    uint16_t            seq_num_          = 0;
};

extern WiFiEngine wifiEngine;

// Promiscuous callback registered with esp_wifi_set_promiscuous_rx_cb
void IRAM_ATTR wifi_sniffer_cb(void* buf, wifi_promiscuous_pkt_type_t type);
