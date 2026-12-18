/*
 * src/services/update.cpp
 *
 * Copyright (c) 2026 DeathManOne
 * https://github.com/DeathManOne
 *
 * This file is part of the HMSoft project.
 *
 * HMSoft is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * HMSoft is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.
 * See the GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with HMSoft.
 * If not, see <https://www.gnu.org/licenses/>.
 */

#include "services/update.h"
#include "security/otaRootCA.h"
#include "utilities/hash.h"
#include "utilities/json/reader.h"

#include <HTTPClient.h>
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <cstring>
#include <esp_ota_ops.h>
#include <esp_system.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>

namespace {
    namespace update = services::update;
    namespace version = utilities::version;
    namespace hash = utilities::hash;
    using update::Snapshot;
    using update::Status;

    constexpr uint16_t HTTP_TIMEOUT_MS = 8000;
    portMUX_TYPE lock = portMUX_INITIALIZER_UNLOCKED;
    Snapshot state;

    class DownloadBody : public Stream {
    public:
        int available() override { return 0; }
        int read() override { return -1; }
        int peek() override { return -1; }
        void flush() override {}
        std::size_t write(uint8_t byte) override { return write(&byte, 1); }
        virtual std::size_t write(const uint8_t* bytes, std::size_t count) override = 0;
    };

    bool matchesByteCount(int reported, std::size_t count) {
        return reported >= 0 && static_cast<std::size_t>(reported) == count;
    }

    bool matchesContentLength(int announced, std::size_t count) {
        return announced < 0 || matchesByteCount(announced, count);
    }

    class ManifestBody final : public DownloadBody {
        std::size_t length = 0;
        bool rejected = false;
        char data[1024] = {};

    public:
        std::size_t capacity() const { return sizeof(data) - 1; }
        const char* text() const { return data; }

        bool complete(int received, int expected) const {
            return !rejected && length != 0 && matchesByteCount(received, length) &&
                   matchesContentLength(expected, length);
        }

        std::size_t write(const uint8_t* bytes, std::size_t count) override {
            if (rejected) { return 0; }
            if (count > capacity() - length || std::memchr(bytes, 0, count)) {
                rejected = true;
                return 0;
            }
            std::memcpy(data + length, bytes, count);
            length += count;
            data[length] = '\0';
            return count;
        }
    };

    Snapshot failure(Status status) {
        Snapshot result;
        result.status = status;
        return result;
    }

    bool openGet(HTTPClient& http, WiFiClientSecure& client, const char* url) {
        client.setCACert(security::otaRootCA::OTA_ROOT_CA);
        http.setConnectTimeout(HTTP_TIMEOUT_MS);
        http.setTimeout(HTTP_TIMEOUT_MS);
        http.setFollowRedirects(HTTPC_STRICT_FOLLOW_REDIRECTS);
        http.setRedirectLimit(5);
        return std::strncmp(url, "https://", 8) == 0 &&
               http.begin(client, url) && http.GET() == HTTP_CODE_OK;
    }

    Snapshot readManifest() {
        if (WiFi.status() != WL_CONNECTED) { return failure(Status::Offline); }
        WiFiClientSecure client;
        HTTPClient http;
        if (!openGet(http, client, DL_FIRMWARE_MANIFEST)) {
            return failure(Status::NetworkError);
        }

        ManifestBody body;
        const int expectedLength = http.getSize();
        if (expectedLength > static_cast<int>(body.capacity())) {
            return failure(Status::InvalidManifest);
        }
        const int receivedLength = http.writeToStream(&body);
        if (!body.complete(receivedLength, expectedLength)) {
            return failure(Status::InvalidManifest);
        }

        const utilities::json::Reader manifest(body.text());
        Snapshot result;
        uint64_t size = 0;
        version::Comparison comparison;
        if (!manifest.valid() ||
            !manifest.string("version", result.version, sizeof(result.version)) ||
            !version::compare(result.version, PROJECT_VERSION, comparison) ||
            !manifest.unsignedInteger("size", size) || size == 0 || size > UINT32_MAX ||
            !manifest.string("sha256", result.sha256, sizeof(result.sha256)) ||
            !hash::normalizeSha256Text(result.sha256, result.sha256, sizeof(result.sha256))) {
            return failure(Status::InvalidManifest);
        }
        result.size = static_cast<uint32_t>(size);
        result.status = comparison == version::Comparison::NEWER ? Status::Available : Status::UpToDate;
        return result;
    }

    void publish(const Snapshot& result) {
        portENTER_CRITICAL(&lock);
        state = result;
        portEXIT_CRITICAL(&lock);
    }

    class FirmwareBody final : public DownloadBody {
        esp_ota_handle_t handle;
        Snapshot transfer;
        hash::Sha256 digest;
        uint32_t received = 0;
        Status error = Status::Installing;

    public:
        FirmwareBody(esp_ota_handle_t handle, const Snapshot& transfer) : handle(handle), transfer(transfer) {}

        bool begin() { return digest.begin(); }

        std::size_t write(const uint8_t* bytes, std::size_t count) override {
            // HTTPClient can retry a short sink write. Keep the first error.
            if (error != Status::Installing) { return 0; }
            if (count > transfer.size - received) {
                error = Status::SizeMismatch;
                return 0;
            }
            if (!digest.update(bytes, count)) {
                error = Status::HashMismatch;
                return 0;
            }
            if (esp_ota_write(handle, bytes, count) != ESP_OK) {
                error = Status::FlashFailed;
                return 0;
            }
            received += static_cast<uint32_t>(count);
            const auto progress = static_cast<uint8_t>((static_cast<uint64_t>(received) * 100) / transfer.size);
            if (progress != transfer.progress) {
                transfer.progress = progress;
                publish(transfer);
            }
            return count;
        }

        Status verify(int downloadResult) {
            if (error != Status::Installing) { return error; }
            if (downloadResult < 0) { return Status::FirmwareUnavailable; }
            if (received != transfer.size || !matchesByteCount(downloadResult, received)) {
                return Status::SizeMismatch;
            }
            char actualHash[hash::SHA256_TEXT_SIZE];
            if (!digest.finish(actualHash, sizeof(actualHash)) || std::strcmp(actualHash, transfer.sha256) != 0) {
                return Status::HashMismatch;
            }
            return Status::Installing;
        }
    };

    Status installFirmware(const Snapshot& candidate) {
        if (WiFi.status() != WL_CONNECTED) { return Status::Offline; }
        const auto* partition = esp_ota_get_next_update_partition(nullptr);
        if (!partition || candidate.size > partition->size) { return Status::FlashFailed; }

        WiFiClientSecure client;
        HTTPClient http;
        if (!openGet(http, client, DL_FIRMWARE)) { return Status::FirmwareUnavailable; }
        const int announcedSize = http.getSize();
        if (!matchesContentLength(announcedSize, candidate.size)) {
            return Status::SizeMismatch;
        }

        esp_ota_handle_t handle;
        if (esp_ota_begin(partition, candidate.size, &handle) != ESP_OK) { return Status::FlashFailed; }
        FirmwareBody body(handle, candidate);
        const Status result = body.begin() ? body.verify(http.writeToStream(&body)) : Status::HashMismatch;
        if (result != Status::Installing) {
            esp_ota_abort(handle);
            return result;
        }
        if (esp_ota_end(handle) != ESP_OK || esp_ota_set_boot_partition(partition) != ESP_OK) {
            return Status::FlashFailed;
        }
        return Status::Restarting;
    }

    void checkTask(void*) {
        publish(readManifest());
        vTaskDelete(nullptr);
    }

    void installTask(void*) {
        const Status result = installFirmware(update::snapshot());
        publish(failure(result));
        if (result == Status::Restarting) {
            vTaskDelay(pdMS_TO_TICKS(1200));
            esp_restart();
        }
        vTaskDelete(nullptr);
    }

    void startUpdateTask(TaskFunction_t task, const char* name) {
        if (xTaskCreate(task, name, 8192, nullptr, 1, nullptr) != pdPASS) {
            publish(failure(Status::Busy));
        }
    }
}

void services::update::check() {
    portENTER_CRITICAL(&lock);
    const bool running = state.status == Status::Checking || isInstallingOrRestarting(state.status);
    if (!running) { state = failure(Status::Checking); }
    portEXIT_CRITICAL(&lock);
    if (running) { return; }
    startUpdateTask(checkTask, "ota-check");
}

void services::update::install() {
    portENTER_CRITICAL(&lock);
    const bool available = state.status == Status::Available;
    if (available) { state.status = Status::Installing; }
    portEXIT_CRITICAL(&lock);
    if (!available) { return; }
    startUpdateTask(installTask, "ota-install");
}

Snapshot services::update::snapshot() {
    portENTER_CRITICAL(&lock);
    const Snapshot result = state;
    portEXIT_CRITICAL(&lock);
    return result;
}
