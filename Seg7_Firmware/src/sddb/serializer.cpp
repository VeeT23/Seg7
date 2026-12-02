#include "sddb/serializer.hpp"

#include <cstring>
#include <algorithm>

namespace sddb::serial
{
    uint32_t read_uint32(const uint8_t* data, size_t size)
    {
        if (!data || size < 4)
            throw std::out_of_range("read_uint32: buffer too small");

        return static_cast<uint32_t>(data[0])
             | (static_cast<uint32_t>(data[1]) << 8)
             | (static_cast<uint32_t>(data[2]) << 16)
             | (static_cast<uint32_t>(data[3]) << 24);
    }

    void write_uint32(uint8_t* data, size_t size, uint32_t value)
    {
        if (!data || size < 4)
            throw std::out_of_range("write_uint32: buffer too small");

        data[0] = static_cast<uint8_t>(value);
        data[1] = static_cast<uint8_t>(value >> 8);
        data[2] = static_cast<uint8_t>(value >> 16);
        data[3] = static_cast<uint8_t>(value >> 24);
    }

    uint8_t read_uint8(const uint8_t* data, size_t size)
    {
        if (!data || size < 1)
            throw std::out_of_range("read_uint8: buffer too small");

        return data[0];
    }

    void write_uint8(uint8_t* data, size_t size, uint8_t value)
    {
        if (!data || size < 1)
            throw std::out_of_range("write_uint8: buffer too small");

        data[0] = value;
    }

    std::string read_utf8(const uint8_t* data, size_t size)
    {
        if (!data && size != 0)
            throw std::out_of_range("read_utf8: null buffer");

        size_t length = 0;

        while (length < size && data[length] != 0)
            ++length;

        return std::string(
            reinterpret_cast<const char*>(data),
            length
        );
    }

    void write_utf8(
        uint8_t* data,
        size_t size,
        std::string_view value,
        bool zero_pad
    )
    {
        if (!data && size != 0)
            throw std::out_of_range("write_utf8: null buffer");

        if (value.size() > size)
            throw std::out_of_range("write_utf8: buffer too small");

        std::memcpy(data, value.data(), value.size());

        if (zero_pad && size > value.size())
        {
            std::memset(
                data + value.size(),
                0,
                size - value.size()
            );
        }
    }

} // namespace sddb::serial