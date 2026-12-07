// src/targets.cpp
#include "targets.h"
#include <Arduino.h>
#include <string.h>

TargetManager targets;

static bool isBroadcastOrZero(const uint8_t* mac) {
    bool all_zero = true;
    bool all_ff   = true;
    for (int i = 0; i < 6; ++i) {
        if (mac[i] != 0x00) all_zero = false;
        if (mac[i] != 0xFF) all_ff   = false;
    }
    return all_zero || all_ff || (mac[0] & 0x01); // reject multicast/broadcast
}

void TargetManager::begin() {
    if (!mutex_) {
        mutex_ = xSemaphoreCreateMutex();
    }
    loadDefaultSSIDs();
}

void TargetManager::clearAPs() {
    if (xSemaphoreTake(mutex_, portMAX_DELAY) == pdTRUE) {
        ap_count_ = 0;
        xSemaphoreGive(mutex_);
    }
}

void TargetManager::upsertAP(const uint8_t* bssid, const char* ssid, int8_t rssi, uint8_t channel, uint8_t enc) {
    if (isBroadcastOrZero(bssid)) return;
    if (xSemaphoreTake(mutex_, pdMS_TO_TICKS(10)) != pdTRUE) return;

    uint32_t now = millis();
    for (size_t i = 0; i < ap_count_; ++i) {
        if (memcmp(aps_[i].bssid, bssid, 6) == 0) {
            if (ssid && ssid[0] != '\0') {
                strncpy(aps_[i].ssid, ssid, DEAUTHER_MAX_SSID_LEN);
                aps_[i].ssid[DEAUTHER_MAX_SSID_LEN] = '\0';
            }
            aps_[i].rssi         = rssi;
            aps_[i].channel      = channel;
            aps_[i].enc_type     = enc;
            aps_[i].last_seen_ms = now;
            xSemaphoreGive(mutex_);
            return;
        }
    }

    if (ap_count_ < MAX_APS) {
        AccessPoint& ap = aps_[ap_count_++];
        memcpy(ap.bssid, bssid, 6);
        if (ssid && ssid[0] != '\0') {
            strncpy(ap.ssid, ssid, DEAUTHER_MAX_SSID_LEN);
            ap.ssid[DEAUTHER_MAX_SSID_LEN] = '\0';
        } else {
            strncpy(ap.ssid, "<hidden>", DEAUTHER_MAX_SSID_LEN);
        }
        ap.rssi         = rssi;
        ap.channel      = channel;
        ap.enc_type     = enc;
        ap.selected     = false;
        ap.last_seen_ms = now;
    }
    xSemaphoreGive(mutex_);
}

bool TargetManager::getAP(size_t idx, AccessPoint& out) const {
    if (xSemaphoreTake(mutex_, pdMS_TO_TICKS(10)) != pdTRUE) return false;
    bool ok = idx < ap_count_;
    if (ok) out = aps_[idx];
    xSemaphoreGive(mutex_);
    return ok;
}

bool TargetManager::selectAP(size_t idx, bool selected) {
    if (xSemaphoreTake(mutex_, pdMS_TO_TICKS(10)) != pdTRUE) return false;
    bool ok = idx < ap_count_;
    if (ok) aps_[idx].selected = selected;
    xSemaphoreGive(mutex_);
    return ok;
}

void TargetManager::clearAPSelection() {
    if (xSemaphoreTake(mutex_, pdMS_TO_TICKS(10)) != pdTRUE) return;
    for (size_t i = 0; i < ap_count_; ++i) aps_[i].selected = false;
    xSemaphoreGive(mutex_);
}

void TargetManager::clearStations() {
    if (xSemaphoreTake(mutex_, portMAX_DELAY) == pdTRUE) {
        sta_count_ = 0;
        xSemaphoreGive(mutex_);
    }
}

void TargetManager::upsertStation(const uint8_t* mac, const uint8_t* bssid, int8_t rssi, uint8_t channel) {
    if (isBroadcastOrZero(mac)) return;
    if (xSemaphoreTake(mutex_, pdMS_TO_TICKS(10)) != pdTRUE) return;

    uint32_t now = millis();
    for (size_t i = 0; i < sta_count_; ++i) {
        if (memcmp(stations_[i].mac, mac, 6) == 0) {
            if (bssid && !isBroadcastOrZero(bssid)) {
                memcpy(stations_[i].bssid, bssid, 6);
            }
            stations_[i].rssi         = rssi;
            stations_[i].channel      = channel;
            stations_[i].last_seen_ms = now;
            xSemaphoreGive(mutex_);
            return;
        }
    }

    if (sta_count_ < MAX_STATIONS) {
        Station& st = stations_[sta_count_++];
        memcpy(st.mac, mac, 6);
        if (bssid) memcpy(st.bssid, bssid, 6);
        else memset(st.bssid, 0, 6);
        st.rssi         = rssi;
        st.channel      = channel;
        st.selected     = false;
        st.last_seen_ms = now;
    }
    xSemaphoreGive(mutex_);
}

bool TargetManager::getStation(size_t idx, Station& out) const {
    if (xSemaphoreTake(mutex_, pdMS_TO_TICKS(10)) != pdTRUE) return false;
    bool ok = idx < sta_count_;
    if (ok) out = stations_[idx];
    xSemaphoreGive(mutex_);
    return ok;
}

bool TargetManager::selectStation(size_t idx, bool selected) {
    if (xSemaphoreTake(mutex_, pdMS_TO_TICKS(10)) != pdTRUE) return false;
    bool ok = idx < sta_count_;
    if (ok) stations_[idx].selected = selected;
    xSemaphoreGive(mutex_);
    return ok;
}

void TargetManager::clearStationSelection() {
    if (xSemaphoreTake(mutex_, pdMS_TO_TICKS(10)) != pdTRUE) return;
    for (size_t i = 0; i < sta_count_; ++i) stations_[i].selected = false;
    xSemaphoreGive(mutex_);
}

void TargetManager::loadDefaultSSIDs() {
    clearSSIDs();
    addSSID("Free_Public_WiFi", 1, false);
    addSSID("Starbucks_Guest", 6, false);
    addSSID("Airport_Free_5G", 11, false);
    addSSID("Hotel_Lobby_WiFi", 1, true);
}

void TargetManager::clearSSIDs() {
    if (xSemaphoreTake(mutex_, portMAX_DELAY) == pdTRUE) {
        ssid_count_ = 0;
        xSemaphoreGive(mutex_);
    }
}

bool TargetManager::addSSID(const char* ssid, uint8_t channel, bool wpa2) {
    if (!ssid || ssid[0] == '\0') return false;
    if (xSemaphoreTake(mutex_, pdMS_TO_TICKS(10)) != pdTRUE) return false;
    bool ok = ssid_count_ < MAX_SSIDS;
    if (ok) {
        SsidEntry& e = ssids_[ssid_count_++];
        strncpy(e.ssid, ssid, DEAUTHER_MAX_SSID_LEN);
        e.ssid[DEAUTHER_MAX_SSID_LEN] = '\0';
        e.channel = (channel >= MIN_CHANNEL && channel <= MAX_CHANNEL) ? channel : 1;
        e.wpa2    = wpa2;
        e.active  = true;
    }
    xSemaphoreGive(mutex_);
    return ok;
}

bool TargetManager::getSSID(size_t idx, SsidEntry& out) const {
    if (xSemaphoreTake(mutex_, pdMS_TO_TICKS(10)) != pdTRUE) return false;
    bool ok = idx < ssid_count_;
    if (ok) out = ssids_[idx];
    xSemaphoreGive(mutex_);
    return ok;
}
