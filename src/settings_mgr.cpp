// src/settings_mgr.cpp
#include "settings_mgr.h"
#include <Preferences.h>
#include <string.h>

SettingsManager settingsMgr;
static Preferences prefs;
static constexpr const char* NVS_NS = "deauther";

void SettingsManager::loadDefaults() {
    memset(&settings_, 0, sizeof(settings_));
    strncpy(settings_.ap_ssid, DEFAULT_AP_SSID, DEAUTHER_MAX_SSID_LEN);
    strncpy(settings_.ap_pass, DEFAULT_AP_PASS, sizeof(settings_.ap_pass) - 1);
    settings_.ap_channel        = DEFAULT_AP_CHAN;
    settings_.deauth_reason     = 0x07; // Class 3 frame received from nonassociated STA
    settings_.packets_per_tick  = 4;
    settings_.attack_delay_ms   = ATTACK_TICK_MS;
    settings_.random_beacon_mac = true;
}

void SettingsManager::begin() {
    loadDefaults();
    if (!prefs.begin(NVS_NS, true)) {
        return;
    }

    String ssid = prefs.getString("ap_ssid", DEFAULT_AP_SSID);
    String pass = prefs.getString("ap_pass", DEFAULT_AP_PASS);
    strncpy(settings_.ap_ssid, ssid.c_str(), DEAUTHER_MAX_SSID_LEN);
    strncpy(settings_.ap_pass, pass.c_str(), sizeof(settings_.ap_pass) - 1);

    settings_.ap_channel        = prefs.getUChar("ap_chan", DEFAULT_AP_CHAN);
    settings_.deauth_reason     = prefs.getUChar("reason", 0x07);
    settings_.packets_per_tick  = prefs.getUShort("pkt_tick", 4);
    settings_.attack_delay_ms   = prefs.getUShort("atk_dly", ATTACK_TICK_MS);
    settings_.random_beacon_mac = prefs.getBool("rnd_mac", true);
    prefs.end();
}

bool SettingsManager::save() {
    if (!prefs.begin(NVS_NS, false)) {
        return false;
    }
    prefs.putString("ap_ssid", settings_.ap_ssid);
    prefs.putString("ap_pass", settings_.ap_pass);
    prefs.putUChar("ap_chan", settings_.ap_channel);
    prefs.putUChar("reason", settings_.deauth_reason);
    prefs.putUShort("pkt_tick", settings_.packets_per_tick);
    prefs.putUShort("atk_dly", settings_.attack_delay_ms);
    prefs.putBool("rnd_mac", settings_.random_beacon_mac);
    prefs.end();
    return true;
}
