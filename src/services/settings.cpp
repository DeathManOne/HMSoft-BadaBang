#include "services/settings.h"
#include "database/nvs.h"

namespace settings = services::settings;
namespace nvs = database::nvs;

bool settings::getTouchCalibration(Calibration& calibration) {
    return nvs::getTouchCalibrationNormal(
        calibration.swapXY, calibration.invertX, calibration.invertY,
        calibration.coeffXA, calibration.coeffXB, calibration.coeffXC,
        calibration.coeffYA, calibration.coeffYB, calibration.coeffYC
    );
}

bool settings::setTouchCalibration(const Calibration& calibration) {
    return nvs::setTouchCalibrationNormal(
        calibration.swapXY, calibration.invertX, calibration.invertY,
        calibration.coeffXA, calibration.coeffXB, calibration.coeffXC,
        calibration.coeffYA, calibration.coeffYB, calibration.coeffYC
    );
}

settings::Bluetooth settings::bluetooth() {
    Bluetooth config;
    config.autoConnect = nvs::getBluetoothAutoConnect();
    nvs::getBluetoothPeer(config.peer, sizeof(config.peer));
    return config;
}

bool settings::setBluetoothAutoConnect(bool enabled) {
    return nvs::setBluetoothAutoConnect(enabled);
}

bool settings::setBluetoothPeer(const char* address) {
    return nvs::setBluetoothPeer(address);
}
