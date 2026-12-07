// src/cli.cpp
#include "cli.h"
#include "wifi_engine.h"
#include "targets.h"
#include "settings_mgr.h"
#include <Arduino.h>
#include <string.h>
#include <stdlib.h>

DeautherCLI cli;

void DeautherCLI::begin() {
    Serial.println(F("\n[ESP32-Deauther] CLI ready. Type 'help' for commands."));
}

void DeautherCLI::update() {
    while (Serial.available()) {
        char c = static_cast<char>(Serial.read());
        if (c == '\r' || c == '\n') {
            if (pos_ > 0) {
                buf_[pos_] = '\0';
                processLine(buf_);
                pos_ = 0;
            }
        } else if (pos_ + 1 < sizeof(buf_)) {
            buf_[pos_++] = c;
        }
    }
}

void DeautherCLI::processLine(const char* line) {
    char cmd[128];
    strncpy(cmd, line, sizeof(cmd) - 1);
    cmd[sizeof(cmd) - 1] = '\0';

    char* tok = strtok(cmd, " \t");
    if (!tok) return;

    if (strcmp(tok, "help") == 0) {
        Serial.println(F("Commands: scan | show | select ap <idx> <0|1> | select sta <idx> <0|1> | deauth | beacon | stop | status | save"));
    } else if (strcmp(tok, "scan") == 0) {
        wifiEngine.startScan(SCAN_DURATION_MS);
        Serial.println(F("[+] Scan started (8s)"));
    } else if (strcmp(tok, "show") == 0) {
        Serial.printf("APs (%u):\n", static_cast<unsigned>(targets.getAPCount()));
        AccessPoint ap{};
        for (size_t i = 0; i < targets.getAPCount(); ++i) {
            if (targets.getAP(i, ap)) {
                Serial.printf("  [%u] %c %-24s %02X:%02X:%02X:%02X:%02X:%02X ch=%u rssi=%d\n",
                    static_cast<unsigned>(i), ap.selected ? '*' : ' ', ap.ssid,
                    ap.bssid[0], ap.bssid[1], ap.bssid[2], ap.bssid[3], ap.bssid[4], ap.bssid[5],
                    ap.channel, ap.rssi);
            }
        }
        Serial.printf("Stations (%u):\n", static_cast<unsigned>(targets.getStationCount()));
        Station st{};
        for (size_t i = 0; i < targets.getStationCount(); ++i) {
            if (targets.getStation(i, st)) {
                Serial.printf("  [%u] %c %02X:%02X:%02X:%02X:%02X:%02X -> %02X:%02X:%02X:%02X:%02X:%02X ch=%u rssi=%d\n",
                    static_cast<unsigned>(i), st.selected ? '*' : ' ',
                    st.mac[0], st.mac[1], st.mac[2], st.mac[3], st.mac[4], st.mac[5],
                    st.bssid[0], st.bssid[1], st.bssid[2], st.bssid[3], st.bssid[4], st.bssid[5],
                    st.channel, st.rssi);
            }
        }
    } else if (strcmp(tok, "select") == 0) {
        char* type = strtok(nullptr, " \t");
        char* idxS = strtok(nullptr, " \t");
        char* valS = strtok(nullptr, " \t");
        if (!type || !idxS || !valS) {
            Serial.println(F("Usage: select <ap|sta> <idx> <0|1>"));
            return;
        }
        size_t idx = static_cast<size_t>(atoi(idxS));
        bool   val = atoi(valS) != 0;
        bool   ok  = (strcmp(type, "ap") == 0) ? targets.selectAP(idx, val) : targets.selectStation(idx, val);
        Serial.println(ok ? F("[+] Selection updated") : F("[-] Invalid index"));
    } else if (strcmp(tok, "deauth") == 0) {
        wifiEngine.startAttack(AttackMode::DEAUTH);
        Serial.println(F("[+] Deauth started"));
    } else if (strcmp(tok, "beacon") == 0) {
        wifiEngine.startAttack(AttackMode::BEACON);
        Serial.println(F("[+] Beacon flood started"));
    } else if (strcmp(tok, "stop") == 0) {
        wifiEngine.stopScan();
        wifiEngine.stopAttack();
        Serial.println(F("[+] Stopped"));
    } else if (strcmp(tok, "status") == 0) {
        Serial.printf("CH=%u TX=%lu RX=%lu FreeHeap=%lu\n",
            wifiEngine.getCurrentChannel(),
            static_cast<unsigned long>(wifiEngine.getPacketsSent()),
            static_cast<unsigned long>(wifiEngine.getPacketsCaptured()),
            static_cast<unsigned long>(ESP.getFreeHeap()));
    } else if (strcmp(tok, "save") == 0) {
        Serial.println(settingsMgr.save() ? F("[+] NVS saved") : F("[-] NVS save failed"));
    } else {
        Serial.println(F("Unknown command. Type 'help'."));
    }
}
