#include "sddb/file/serial.hpp"

#include <limits>
#include <cstring>
#include <stdexcept>

namespace sddb::serial
{
    static_assert(std::numeric_limits<float>::is_iec559,
                  "Float must use IEEE-754 representation");
    static_assert(std::numeric_limits<double>::is_iec559,
                  "Double must use IEEE-754 representation");

    // =============================================================================
    //                                  Bool
    // =============================================================================

    bool read_bool(const uint8_t *data, size_t size)
    {
        return read_uint8(data, size) != 0;
    }

    void write_bool(uint8_t *data, size_t size, bool value)
    {
        write_uint8(data, size, value ? 1 : 0);
    }

    // =============================================================================
    //                          Unsigned Integers
    // =============================================================================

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

    uint16_t read_uint16(const uint8_t *data, size_t size)
    {
        if (!data || size < 2)
            throw std::out_of_range("read_uint16: buffer too small");

        return static_cast<uint16_t>(data[0]) |
               (static_cast<uint16_t>(data[1]) << 8);
    }

    void write_uint16(uint8_t *data, size_t size, uint16_t value)
    {
        if (!data || size < 2)
            throw std::out_of_range("write_uint16: buffer too small");

        data[0] = static_cast<uint8_t>(value);
        data[1] = static_cast<uint8_t>(value >> 8);
    }

    uint32_t read_uint32(const uint8_t *data, size_t size)
    {
        if (!data || size < 4)
            throw std::out_of_range("read_uint32: buffer too small");

        return static_cast<uint32_t>(data[0]) |
               (static_cast<uint32_t>(data[1]) << 8) |
               (static_cast<uint32_t>(data[2]) << 16) |
               (static_cast<uint32_t>(data[3]) << 24);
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

    uint64_t read_uint64(const uint8_t *data, size_t size)
    {
        if (!data || size < 8)
            throw std::out_of_range("read_uint64: buffer too small");

        return static_cast<uint64_t>(data[0]) |
               (static_cast<uint64_t>(data[1]) << 8) |
               (static_cast<uint64_t>(data[2]) << 16) |
               (static_cast<uint64_t>(data[3]) << 24) |
               (static_cast<uint64_t>(data[4]) << 32) |
               (static_cast<uint64_t>(data[5]) << 40) |
               (static_cast<uint64_t>(data[6]) << 48) |
               (static_cast<uint64_t>(data[7]) << 56);
    }

    void write_uint64(uint8_t *data, size_t size, uint64_t value)
    {
        if (!data || size < 8)
            throw std::out_of_range("write_uint64: buffer too small");

        data[0] = static_cast<uint8_t>(value);
        data[1] = static_cast<uint8_t>(value >> 8);
        data[2] = static_cast<uint8_t>(value >> 16);
        data[3] = static_cast<uint8_t>(value >> 24);
        data[4] = static_cast<uint8_t>(value >> 32);
        data[5] = static_cast<uint8_t>(value >> 40);
        data[6] = static_cast<uint8_t>(value >> 48);
        data[7] = static_cast<uint8_t>(value >> 56);
    }

    // =============================================================================
    //                          Signed Integers
    // =============================================================================

    int8_t read_int8(const uint8_t *data, size_t size)
    {
        if (!data || size < 1)
            throw std::out_of_range("read_int8: buffer too small");

        int8_t value;
        uint8_t bits = read_uint8(data, size);

        std::memcpy(&value, &bits, sizeof(int8_t));

        return value;
    }

    void write_int8(uint8_t *data, size_t size, int8_t value)
    {
        if (!data || size < 1)
            throw std::out_of_range("write_int8: buffer too small");

        uint8_t bits;
        std::memcpy(&bits, &value, sizeof(int8_t));

        write_uint8(data, size, bits);
    }

    int16_t read_int16(const uint8_t *data, size_t size)
    {
        if (!data || size < 2)
            throw std::out_of_range("read_int16: buffer too small");

        int16_t value;
        uint16_t bits = read_uint16(data, size);

        std::memcpy(&value, &bits, sizeof(int16_t));

        return value;
    }

    void write_int16(uint8_t *data, size_t size, int16_t value)
    {
        if (!data || size < 2)
            throw std::out_of_range("write_int16: buffer too small");

        uint16_t bits;
        std::memcpy(&bits, &value, sizeof(int16_t));

        write_uint16(data, size, bits);
    }

    int32_t read_int32(const uint8_t *data, size_t size)
    {
        if (!data || size < 4)
            throw std::out_of_range("read_int32: buffer too small");

        int32_t value;
        uint32_t bits = read_uint32(data, size);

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

    int64_t read_int64(const uint8_t *data, size_t size)
    {
        if (!data || size < 8)
            throw std::out_of_range("read_int64: buffer too small");

        int64_t value;
        uint64_t bits = read_uint64(data, size);

        std::memcpy(&value, &bits, sizeof(int64_t));

        return value;
    }

    void write_int64(uint8_t *data, size_t size, int64_t value)
    {
        if (!data || size < 8)
            throw std::out_of_range("write_int64: buffer too small");

        uint64_t bits;
        std::memcpy(&bits, &value, sizeof(int64_t));

        write_uint64(data, size, bits);
    }

    // =============================================================================
    //                                 Floats
    // =============================================================================

    float read_float32(const uint8_t *data, size_t size)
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

    void write_float32(uint8_t *data, size_t size, float value)
    {

        if (!data || size < sizeof(float))
            throw std::out_of_range("write_iee754: buffer too small");

        static_assert(sizeof(float) == sizeof(uint32_t),
                      "IEEE-754 float must be 32 bits");

        uint32_t bits;
        std::memcpy(&bits, &value, sizeof(float));

        write_uint32(data, size, bits);
    }

    double read_float64(const uint8_t *data, size_t size)
    {
        if (!data || size < sizeof(double))
            throw std::out_of_range("read_float64: buffer too small");

        static_assert(sizeof(double) == sizeof(uint64_t),
                      "IEEE-754 double must be 64 bits");

        uint64_t bits = read_uint64(data, size);

        double value;
        std::memcpy(&value, &bits, sizeof(double));

        return value;
    }

    void write_float64(uint8_t *data, size_t size, double value)
    {
        if (!data || size < sizeof(double))
            throw std::out_of_range("write_float64: buffer too small");

        static_assert(sizeof(double) == sizeof(uint64_t),
                      "IEEE-754 double must be 64 bits");

        uint64_t bits;
        std::memcpy(&bits, &value, sizeof(double));

        write_uint64(data, size, bits);
    }

    // =============================================================================
    //                                 UTF-8
    // =============================================================================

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

} // namespace sddb::serial