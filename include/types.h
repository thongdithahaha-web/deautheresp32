// include/types.h
#pragma once

#include <stdint.h>
#include <stdbool.h>
#include "config.h"

#pragma pack(push, 1)
struct wifi_ieee80211_mac_hdr_t {
    uint16_t frame_ctrl;
    uint16_t duration_id;
    uint8_t  addr1[6]; // Receiver / Destination
    uint8_t  addr2[6]; // Transmitter / Source
    uint8_t  addr3[6]; // BSSID / Filtering
    uint16_t seq_ctrl;
};

struct wifi_ieee80211_packet_t {
    wifi_ieee80211_mac_hdr_t hdr;
    uint8_t payload[0];
};
#pragma pack(pop)

struct AccessPoint {
    uint8_t  bssid[6];
    char     ssid[DEAUTHER_MAX_SSID_LEN + 1];
    int8_t   rssi;
    uint8_t  channel;
    uint8_t  enc_type; // 0=Open, 1=WEP, 2=WPA/WPA2
    bool     selected;
    uint32_t last_seen_ms;
};

struct Station {
    uint8_t  mac[6];
    uint8_t  bssid[6]; // Associated or probed AP BSSID (00.. if broadcast probe)
    int8_t   rssi;
    uint8_t  channel;
    bool     selected;
    uint32_t last_seen_ms;
};

struct SsidEntry {
    char    ssid[DEAUTHER_MAX_SSID_LEN + 1];
    uint8_t channel;
    bool    wpa2;
    bool    active;
};

enum class AttackMode : uint8_t {
    IDLE = 0,
    DEAUTH,
    BEACON,
    DEAUTH_AND_BEACON
};

struct DeautherSettings {
    char     ap_ssid[DEAUTHER_MAX_SSID_LEN + 1];
    char     ap_pass[64];
    uint8_t  ap_channel;
    uint8_t  deauth_reason;
    uint16_t packets_per_tick;
    uint16_t attack_delay_ms;
    bool     random_beacon_mac;
};
