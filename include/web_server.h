// include/web_server.h
#pragma once

#include <WebServer.h>

class DeautherWebServer {
public:
    void begin();
    void handleClient();

private:
    WebServer server_{80};

    void handleRoot();
    void handleTargets();
    void handleSelect();
    void handleScan();
    void handleDeauth();
    void handleBeacon();
    void handleSettings();
};

extern DeautherWebServer webUI;
