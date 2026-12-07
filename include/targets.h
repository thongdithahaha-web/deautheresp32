// include/targets.h
#pragma once

#include "types.h"
#include <freertos/FreeRTOS.h>
#include <freertos/semphr.h>

class TargetManager {
public:
    void begin();

    // Access Points
    void clearAPs();
    void upsertAP(const uint8_t* bssid, const char* ssid, int8_t rssi, uint8_t channel, uint8_t enc);
    size_t getAPCount() const { return ap_count_; }
    bool getAP(size_t idx, AccessPoint& out) const;
    bool selectAP(size_t idx, bool selected);
    void clearAPSelection();

    // Stations
    void clearStations();
    void upsertStation(const uint8_t* mac, const uint8_t* bssid, int8_t rssi, uint8_t channel);
    size_t getStationCount() const { return sta_count_; }
    bool getStation(size_t idx, Station& out) const;
    bool selectStation(size_t idx, bool selected);
    void clearStationSelection();

    // Beacon SSIDs
    void loadDefaultSSIDs();
    void clearSSIDs();
    bool addSSID(const char* ssid, uint8_t channel, bool wpa2);
    size_t getSSIDCount() const { return ssid_count_; }
    bool getSSID(size_t idx, SsidEntry& out) const;

private:
    SemaphoreHandle_t mutex_ = nullptr;
    AccessPoint aps_[MAX_APS]{};
    Station     stations_[MAX_STATIONS]{};
    SsidEntry   ssids_[MAX_SSIDS]{};
    size_t ap_count_   = 0;
    size_t sta_count_  = 0;
    size_t ssid_count_ = 0;
};

extern TargetManager targets;
