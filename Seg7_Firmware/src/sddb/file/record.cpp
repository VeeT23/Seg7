#include "sddb/file/record.hpp"
#include "sddb/file/serial.hpp"

#include <stdexcept>
#include <algorithm>
#include <type_traits>
#include <utility>
#include <CRC32.h>

using namespace sddb;

namespace
{
    constexpr size_t CHECKSUM_SIZE = sizeof(Checksum);

    Checksum calculate_checksum(
        const uint8_t *buffer,
        size_t size)
    {
        CRC32 crc;
        crc.update(buffer, size);
        return crc.finalize();
    }
}

DataWidth sddb::get_width_of_type(const DataType type)
{
    switch (type)
    {
    case DataType::BOOL:
        return 1;
    case DataType::INT32:
    case DataType::FLOAT:
        return 4;
    case DataType::STRING:
        return 64;
    default:
        return 0;
    }
}

size_t Record::get_width(
    const KeyWidth k_width,
    const DataWidth d_width)
{
    return k_width + d_width + CHECKSUM_SIZE;
}

Record Record::read(
    const uint8_t *buffer,
    size_t size,
    DataType expected_type,
    KeyWidth k_width,
    DataWidth d_width)
{
    const size_t key_size = static_cast<size_t>(k_width);
    const size_t data_size = static_cast<size_t>(d_width);

    const size_t record_size = key_size + data_size;
    const size_t total_size = record_size + CHECKSUM_SIZE;


    if (!buffer || size < total_size)
        throw std::out_of_range("read_record: buffer too small");

    // Check whether the record is empty (all zeros).
    bool empty = true;

    for (size_t i = 0; i < total_size; ++i)
    {
        if (buffer[i] != 0)
        {
            empty = false;
            break;
        }
    }

    if (empty)
        return Record{};
    
    // Read stored checksum.
    const uint32_t stored_checksum =
        serial::read_uint32(buffer + record_size, CHECKSUM_SIZE);

    // Calculate checksum over key and data.
    const uint32_t calculated_checksum =
        calculate_checksum(buffer, record_size);

    if (stored_checksum != calculated_checksum)
        throw std::runtime_error("read_record: checksum mismatch");

    // Read key.
    std::string key = serial::read_utf8(buffer, key_size);

    const uint8_t *value = buffer + key_size;

    RecordData result;

    switch (expected_type)
    {
    case DataType::BOOL:
    {
        if (data_size != 1)
            throw std::invalid_argument("Invalid bool width");

        result = serial::read_uint8(value, data_size) != 0;
        break;
    }

    case DataType::INT32:
    {
        if (data_size != 4)
            throw std::invalid_argument("Invalid int32 width");

        result = serial::read_int32(value, data_size);
        break;
    }

    case DataType::FLOAT:
    {
        if (data_size != 4)
            throw std::invalid_argument("Invalid float width");

        result = serial::read_ieee754(value, data_size);
        break;
    }

    case DataType::STRING:
    {
        result = serial::read_utf8(value, data_size);
        break;
    }

    default:
        throw std::invalid_argument("Unsupported record data type");
    }

    return Record{std::move(key), std::move(result)};
}

void Record::write(
    uint8_t *buffer,
    size_t size,
    KeyWidth k_width,
    DataWidth d_width) const
{
    const size_t key_size = static_cast<size_t>(k_width);
    const size_t data_size = static_cast<size_t>(d_width);

    const size_t record_size = key_size + data_size;
    const size_t total_size = record_size + CHECKSUM_SIZE;

    if (!buffer || size < total_size)
        throw std::out_of_range("write_record: buffer too small");

    if (is_empty()) // If the record is empty write all zeros
    {
        for (size_t i = 0; i < total_size; i++)
        {
            buffer[i] = 0;
        }
        return;
    }

    // Write key.
    serial::write_utf8(buffer, key_size, key);

    uint8_t *value = buffer + key_size;

    // Write value.
    std::visit(
        [&](const auto &item)
        {
            using T = std::decay_t<decltype(item)>;

            if constexpr (std::is_same_v<T, bool>)
            {
                if (data_size != 1)
                    throw std::invalid_argument("Invalid bool width");

                serial::write_uint8(value, data_size, item ? 1 : 0);
            }
            else if constexpr (std::is_same_v<T, int32_t>)
            {
                if (data_size != 4)
                    throw std::invalid_argument("Invalid int32 width");

                serial::write_int32(value, data_size, item);
            }
            else if constexpr (std::is_same_v<T, float>)
            {
                if (data_size != 4)
                    throw std::invalid_argument("Invalid float width");

                serial::write_ieee754(value, data_size, item);
            }
            else if constexpr (std::is_same_v<T, std::string>)
            {
                serial::write_utf8(value, data_size, item);
            }
        },
        data);

    // Calculate CRC32 over key and data.
    const uint32_t checksum =
        calculate_checksum(buffer, record_size);

    // Append checksum.
    serial::write_uint32(
        buffer + record_size,
        CHECKSUM_SIZE,
        checksum);
}

bool Record::is_empty() const
{
    return key.empty();
}