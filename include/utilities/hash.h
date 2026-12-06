/*
 * include/utilities/hash.h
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

#pragma once

#include <cstddef>
#include <cstdint>

#include <mbedtls/sha256.h>

namespace utilities::hash {
    /**
     * Size of a SHA-256 digest in bytes.
     */
    constexpr size_t SHA256_DIGEST_SIZE = 32;

    constexpr size_t SHA256_HEX_LENGTH = SHA256_DIGEST_SIZE * 2;

    /**
     * Size of a null-terminated SHA-256 hexadecimal string.
     */
    constexpr size_t SHA256_TEXT_SIZE = SHA256_HEX_LENGTH + 1;

    /**
     * Checks whether a string is a valid SHA-256 hash.
     * @param value SHA-256 hash as a null-terminated hexadecimal string.
     * @return `true` when the string is a valid SHA-256 hash, otherwise `false`.
     */
    bool isSha256Text(const char* value);

    /**
     * Validates and normalizes a SHA-256 hash string to lowercase.
     * @param input  Source SHA-256 hash.
     * @param output Destination buffer.
     * @param size   Size of the destination buffer in bytes.
     * @return `true` when the normalized hash was successfully written, otherwise `false`.
     */
    bool normalizeSha256Text(const char* input, char* output, size_t size);

    /**
     * @brief Incremental SHA-256 hashing context.
     */
    class Sha256 final {
        public:
            /**
             * Constructs a new SHA-256 context.
             */
            Sha256();

            /**
             * Releases the SHA-256 context.
             */
            ~Sha256();

            /**
             * Copy constructor is disabled.
             */
            Sha256(const Sha256 &) = delete;

            /**
             * Copy assignment operator is disabled.
             */
            Sha256 &operator=(const Sha256 &) = delete;

            /**
             * Move constructor is disabled.
             */
            Sha256(Sha256 &&) = delete;

            /**
             * Move assignment operator is disabled.
             */
            Sha256 &operator=(Sha256 &&) = delete;

            /**
             * Initializes a new incremental SHA-256 computation.
             * @return `true` when the context was successfully initialized, otherwise `false`.
             */
            bool begin();

            /**
             * Adds data to the current SHA-256 computation.
             * @param data Pointer to the input data.
             * @param size Size of the input data in bytes.
             * @return `true` when the data was successfully processed, otherwise `false`.
             */
            bool update(const uint8_t* data, size_t size);

            /**
             * Finalizes the current SHA-256 computation and writes the hexadecimal digest.
             * @param output Destination buffer.
             * @param size Size of the destination buffer in bytes.
             * @return `true` when the hash was successfully written, otherwise `false`.
             */
            bool finish(char* output, size_t size);
        private:
            mbedtls_sha256_context _context;
            bool _active = false;
    };
}
