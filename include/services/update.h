#pragma once

#include "utilities/version.h"

namespace services::update {
    enum class Status {
        Idle, Checking, UpToDate, Available, Offline, NetworkError, InvalidManifest, Busy,
        Installing, FirmwareUnavailable, SizeMismatch, HashMismatch, FlashFailed, Restarting
    };

    struct Snapshot {
        Status status = Status::Idle;
        char version[utilities::version::TEXT_SIZE] = {};
        char sha256[65] = {};
        uint32_t size = 0;
        uint8_t progress = 0;
    };

    void check();
    void install();
    Snapshot snapshot();
}
