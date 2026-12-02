#pragma once

#include <cstdint>
#include <cstddef>
#include <string>
#include <string_view>
#include <stdexcept>

namespace sddb::serial
{
    // Integer serialization
    uint32_t read_uint32(const uint8_t* data, size_t size);
    void write_uint32(uint8_t* data, size_t size, uint32_t value);

    // Single byte serialization
    uint8_t read_uint8(const uint8_t* data, size_t size);
    void write_uint8(uint8_t* data, size_t size, uint8_t value);

    // UTF-8 serialization
    std::string read_utf8(const uint8_t* data, size_t size);
    void write_utf8(
        uint8_t* data,
        size_t size,
        std::string_view value,
        bool zero_pad = true
    );

} // namespace sddb::serial