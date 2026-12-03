#include "sddb/file/serial.hpp"

#include <limits>
#include <cstring>

namespace sddb::serial
{
    static_assert(std::numeric_limits<float>::is_iec559,
                  "Float must use IEEE-754 representation");

    uint32_t read_uint32(const uint8_t *data, size_t size)
    {
        if (!data || size < 4)
            throw std::out_of_range("read_uint32: buffer too small");

        return static_cast<uint32_t>(data[0]) | (static_cast<uint32_t>(data[1]) << 8) | (static_cast<uint32_t>(data[2]) << 16) | (static_cast<uint32_t>(data[3]) << 24);
    }

    void write_uint32(uint8_t *data, size_t size, uint32_t value)
    {
        if (!data || size < 4)
            throw std::out_of_range("write_uint32: buffer too small");

        data[0] = static_cast<uint8_t>(value);
        data[1] = static_cast<uint8_t>(value >> 8);
        data[2] = static_cast<uint8_t>(value >> 16);
        data[3] = static_cast<uint8_t>(value >> 24);
    }

    int32_t read_int32(const uint8_t *data, size_t size)
    {
        if (!data || size < 4)
            throw std::out_of_range("read_int32: buffer too small");

        uint32_t bits = read_uint32(data, size);

        int32_t value;
        std::memcpy(&value, &bits, sizeof(int32_t));

        return value;
    }

    void write_int32(uint8_t *data, size_t size, int32_t value)
    {
        if (!data || size < 4)
            throw std::out_of_range("write_int32: buffer too small");

        uint32_t bits;
        std::memcpy(&bits, &value, sizeof(int32_t));

        write_uint32(data, size, bits);
    }

    uint16_t read_uint16(const uint8_t *data, size_t size)
    {
        if (!data || size < 2)
            throw std::out_of_range("read_uint16: buffer too small");

        return static_cast<uint16_t>(data[0]) | (static_cast<uint16_t>(data[1]) << 8);
    }

    void write_uint16(uint8_t *data, size_t size, uint16_t value)
    {
        if (!data || size < 2)
            throw std::out_of_range("write_uint16: buffer too small");

        data[0] = static_cast<uint8_t>(value);
        data[1] = static_cast<uint8_t>(value >> 8);
    }

    uint8_t read_uint8(const uint8_t *data, size_t size)
    {
        if (!data || size < 1)
            throw std::out_of_range("read_uint8: buffer too small");

        return data[0];
    }

    void write_uint8(uint8_t *data, size_t size, uint8_t value)
    {
        if (!data || size < 1)
            throw std::out_of_range("write_uint8: buffer too small");

        data[0] = value;
    }

    std::string read_utf8(const uint8_t *data, size_t size)
    {
        if (!data && size != 0)
            throw std::out_of_range("read_utf8: null buffer");

        size_t length = 0;

        while (length < size && data[length] != 0)
            ++length;

        return std::string(
            reinterpret_cast<const char *>(data),
            length);
    }

    void write_utf8(
        uint8_t *data,
        size_t size,
        std::string_view value,
        bool zero_pad)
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
                size - value.size());
        }
    }

    float read_ieee754(const uint8_t *data, size_t size)
    {
        if (!data || size < sizeof(float))
            throw std::out_of_range("read_iee754: buffer too small");

        static_assert(sizeof(float) == sizeof(uint32_t),
                      "IEEE-754 float must be 32 bits");

        uint32_t bits = read_uint32(data, size);

        float value;
        std::memcpy(&value, &bits, sizeof(float));

        return value;
    }

    void write_ieee754(uint8_t *data, size_t size, float value)
    {

        if (!data || size < sizeof(float))
            throw std::out_of_range("write_iee754: buffer too small");

        static_assert(sizeof(float) == sizeof(uint32_t),
                      "IEEE-754 float must be 32 bits");

        uint32_t bits;
        std::memcpy(&bits, &value, sizeof(float));

        write_uint32(data, size, bits);
    }

} // namespace sddb::serial