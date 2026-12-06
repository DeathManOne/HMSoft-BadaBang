#pragma once

#include "services/wifi.h"
#include <string>

namespace ST7796S { class MSP4021; }

namespace screens {
    class Wifi final {
        enum class Field { None, Network, Password };
        Field field = Field::None;
        std::string ssid;
        std::string password;
        const char* error = nullptr;

    public:
        enum class Action { None, Back, Redraw, Connect };

        void open();
        void draw(ST7796S::MSP4021& tft, services::wifi::Status status);
        Action handleTouch(ST7796S::MSP4021& tft, int x, int y);
        const char* network() const { return ssid.c_str(); }
        const char* passphrase() const { return password.c_str(); }
        void clearPassword() { password.clear(); }
    };
}
