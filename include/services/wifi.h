#pragma once

#include <string>

namespace services::wifi {
    enum class Status { Offline, Connecting, Connected, ConnectedSaveFailed, Failed };

    void begin();
    bool autoConnectEnabled();
    bool setAutoConnect(bool enabled);
    void connect(const char* ssid, const char* password);
    std::string savedNetwork();
    bool connectSaved(const char* expectedNetwork = nullptr);
    void disconnect();
    Status poll();
}
