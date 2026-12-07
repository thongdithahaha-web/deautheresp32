// include/settings_mgr.h
#pragma once

#include "types.h"

class SettingsManager {
public:
    void begin();
    void loadDefaults();
    bool save();
    DeautherSettings& get() { return settings_; }
    const DeautherSettings& get() const { return settings_; }

private:
    DeautherSettings settings_{};
};

extern SettingsManager settingsMgr;
