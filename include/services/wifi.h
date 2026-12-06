#pragma once

namespace services::wifi {
    enum class Status { Offline, Connecting, Connected, ConnectedSaveFailed, Failed };

    void begin();
    bool autoConnectEnabled();
    bool setAutoConnect(bool enabled);
    void connect(const char* ssid, const char* password);
    bool connectSaved();
    Status poll();
}
