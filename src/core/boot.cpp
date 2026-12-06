#include "core/boot.h"

#include "services/display.h"
#include "services/gameplay.h"
#include "services/storage.h"
#include "services/wifi.h"

namespace boot = core::boot;
namespace bluetooth = services::bluetooth;
namespace display = services::display;
namespace gameplay = services::gameplay;

void boot::run(bluetooth::HitHandler onHit) {
    bluetooth::begin(onHit);
    display::begin();
    services::storage::begin();
    services::wifi::begin();
    display::update(gameplay::snapshot(), bluetooth::isConnected(), gameplay::isRunning());
}
