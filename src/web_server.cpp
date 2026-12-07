// src/web_server.cpp
#include "web_server.h"
#include "web_ui.h"
#include "wifi_engine.h"
#include "targets.h"
#include "settings_mgr.h"
#include <Arduino.h>
#include <stdio.h>

DeautherWebServer webUI;

static void formatMac(const uint8_t* m, char* out, size_t len) {
    snprintf(out, len, "%02X:%02X:%02X:%02X:%02X:%02X", m[0], m[1], m[2], m[3], m[4], m[5]);
}

static const char* encToStr(uint8_t enc) {
    switch (enc) {
        case 1: return "WEP";
        case 2: return "WPA2";
        default: return "OPEN";
    }
}

static const char* modeToStr(AttackMode m) {
    switch (m) {
        case AttackMode::DEAUTH: return "DEAUTH";
        case AttackMode::BEACON: return "BEACON";
        case AttackMode::DEAUTH_AND_BEACON: return "DEAUTH+BEACON";
        default: return "IDLE";
    }
}

void DeautherWebServer::begin() {
    server_.on("/", HTTP_GET, [this]() { handleRoot(); });
    server_.on("/targets", HTTP_GET, [this]() { handleTargets(); });
    server_.on("/select", HTTP_GET, [this]() { handleSelect(); });
    server_.on("/scan", HTTP_GET, [this]() { handleScan(); });
    server_.on("/deauth", HTTP_GET, [this]() { handleDeauth(); });
    server_.on("/beacon", HTTP_GET, [this]() { handleBeacon(); });
    server_.on("/settings", HTTP_GET, [this]() { handleSettings(); });
    server_.begin();
}

void DeautherWebServer::handleClient() {
    server_.handleClient();
}

void DeautherWebServer::handleRoot() {
    server_.send_P(200, "text/html", INDEX_HTML);
}

void DeautherWebServer::handleTargets() {
    String json;
    json.reserve(4096);
    json += "{\"mode\":\"";
    json += modeToStr(wifiEngine.getAttackMode());
    json += "\",\"ch\":";
    json += String(wifiEngine.getCurrentChannel());
    json += ",\"tx\":";
    json += String(wifiEngine.getPacketsSent());
    json += ",\"rx\":";
    json += String(wifiEngine.getPacketsCaptured());
    json += ",\"scanning\":";
    json += wifiEngine.isScanning() ? "true" : "false";

    char mac1[18], mac2[18];

    json += ",\"aps\":[";
    AccessPoint ap{};
    size_t ap_cnt = targets.getAPCount();
    for (size_t i = 0; i < ap_cnt; ++i) {
        if (!targets.getAP(i, ap)) continue;
        if (i > 0) json += ",";
        formatMac(ap.bssid, mac1, sizeof(mac1));
        String safeSsid = String(ap.ssid);
        safeSsid.replace("\"", "\\\"");
        json += "{\"ssid\":\"" + safeSsid + "\",\"bssid\":\"" + String(mac1) +
                "\",\"ch\":" + String(ap.channel) + ",\"rssi\":" + String(ap.rssi) +
                ",\"enc\":\"" + encToStr(ap.enc_type) + "\",\"sel\":" + (ap.selected ? "true" : "false") + "}";
    }
    json += "]";

    json += ",\"stas\":[";
    Station sta{};
    size_t sta_cnt = targets.getStationCount();
    for (size_t i = 0; i < sta_cnt; ++i) {
        if (!targets.getStation(i, sta)) continue;
        if (i > 0) json += ",";
        formatMac(sta.mac, mac1, sizeof(mac1));
        formatMac(sta.bssid, mac2, sizeof(mac2));
        json += "{\"mac\":\"" + String(mac1) + "\",\"bssid\":\"" + String(mac2) +
                "\",\"ch\":" + String(sta.channel) + ",\"rssi\":" + String(sta.rssi) +
                ",\"sel\":" + (sta.selected ? "true" : "false") + "}";
    }
    json += "]";

    json += ",\"ssids\":[";
    SsidEntry se{};
    size_t ssid_cnt = targets.getSSIDCount();
    for (size_t i = 0; i < ssid_cnt; ++i) {
        if (!targets.getSSID(i, se)) continue;
        if (i > 0) json += ",";
        String safeSsid = String(se.ssid);
        safeSsid.replace("\"", "\\\"");
        json += "{\"ssid\":\"" + safeSsid + "\",\"ch\":" + String(se.channel) +
                ",\"wpa2\":" + (se.wpa2 ? "true" : "false") + "}";
    }
    json += "]}";

    server_.send(200, "application/json", json);
}

void DeautherWebServer::handleSelect() {
    String type = server_.arg("type");
    size_t idx  = static_cast<size_t>(server_.arg("idx").toInt());
    bool   val  = server_.arg("val").toInt() != 0;

    bool ok = false;
    if (type == "ap") ok = targets.selectAP(idx, val);
    else if (type == "sta") ok = targets.selectStation(idx, val);

    server_.send(ok ? 200 : 400, "application/json", ok ? "{\"ok\":true}" : "{\"ok\":false}");
}

void DeautherWebServer::handleScan() {
    String act = server_.arg("action");
    if (act == "stop") {
        wifiEngine.stopScan();
    } else {
        uint32_t dur = server_.hasArg("ms") ? static_cast<uint32_t>(server_.arg("ms").toInt()) : SCAN_DURATION_MS;
        wifiEngine.startScan(dur);
    }
    server_.send(200, "application/json", "{\"ok\":true}");
}

void DeautherWebServer::handleDeauth() {
    String act = server_.arg("action");
    if (act == "stop") {
        wifiEngine.stopAttack();
    } else {
        wifiEngine.startAttack(AttackMode::DEAUTH);
    }
    server_.send(200, "application/json", "{\"ok\":true}");
}

void DeautherWebServer::handleBeacon() {
    String act = server_.arg("action");
    if (act == "stop") {
        wifiEngine.stopAttack();
    } else if (act == "clear") {
        targets.clearSSIDs();
    } else if (act == "add") {
        String ssid = server_.arg("ssid");
        uint8_t ch  = static_cast<uint8_t>(server_.arg("ch").toInt());
        bool wpa2   = server_.arg("wpa2").toInt() != 0;
        targets.addSSID(ssid.c_str(), ch, wpa2);
    } else {
        wifiEngine.startAttack(AttackMode::BEACON);
    }
    server_.send(200, "application/json", "{\"ok\":true}");
}

void DeautherWebServer::handleSettings() {
    DeautherSettings& cfg = settingsMgr.get();
    if (server_.hasArg("reason")) cfg.deauth_reason     = static_cast<uint8_t>(server_.arg("reason").toInt());
    if (server_.hasArg("pkt"))    cfg.packets_per_tick  = static_cast<uint16_t>(server_.arg("pkt").toInt());
    if (server_.hasArg("delay"))  cfg.attack_delay_ms   = static_cast<uint16_t>(server_.arg("delay").toInt());
    if (server_.hasArg("rnd"))    cfg.random_beacon_mac = server_.arg("rnd").toInt() != 0;
    bool saved = settingsMgr.save();
    server_.send(200, "application/json", saved ? "{\"saved\":true}" : "{\"saved\":false}");
}
