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

    Checksum calculate_checksum(
        const uint8_t *buffer,
        size_t size)
    {
        CRC32 crc;
        crc.update(buffer, size);
        return crc.finalize();
    }
}

Record::Record(RecordKey key, DataType type)
{
    this->key = key;

    switch (type)
    {
        case DataType::BOOL:
            data.emplace<bool>(false);
            break;

        case DataType::INT8:
            data.emplace<int8_t>(0);
            break;

        case DataType::INT16:
            data.emplace<int16_t>(0);
            break;

        case DataType::INT32:
            data.emplace<int32_t>(0);
            break;

        case DataType::INT64:
            data.emplace<int64_t>(0);
            break;

        case DataType::UINT8:
            data.emplace<uint8_t>(0);
            break;

        case DataType::UINT16:
            data.emplace<uint16_t>(0);
            break;

        case DataType::UINT32:
            data.emplace<uint32_t>(0);
            break;

        case DataType::UINT64:
            data.emplace<uint64_t>(0);
            break;

        case DataType::FLOAT32:
            data.emplace<float>(0.0f);
            break;

        case DataType::FLOAT64:
            data.emplace<double>(0.0);
            break;

        case DataType::STRING:
            data.emplace<std::string>("");
            break;
    }
}

Record Record::read(
    const uint8_t *buffer,
    size_t size,
    RecordIdentity expected_identity)
{
    const size_t record_size = expected_identity.key_size + expected_identity.data_size;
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
    std::string key = serial::read_utf8(buffer, expected_identity.key_size);

    const uint8_t *value = buffer + expected_identity.key_size;

    RecordData result;

    switch (expected_identity.data_type)
    {
    case DataType::BOOL:
    {
        result = serial::read_uint8(value, expected_identity.data_size) != 0;
        break;
    }
    case DataType::INT8:
    {
        result = serial::read_int8(value, expected_identity.data_size);
        break;
    }
    case DataType::INT16:
    {
        result = serial::read_int16(value, expected_identity.data_size);
        break;
    }
    case DataType::INT32:
    {
        result = serial::read_int32(value, expected_identity.data_size);
        break;
    }
    case DataType::INT64:
    {
        result = serial::read_int64(value, expected_identity.data_size);
        break;
    }
    case DataType::UINT8:
    {
        result = serial::read_uint8(value, expected_identity.data_size);
        break;
    }
    case DataType::UINT16:
    {
        result = serial::read_uint16(value, expected_identity.data_size);
        break;
    }
    case DataType::UINT32:
    {
        result = serial::read_uint32(value, expected_identity.data_size);
        break;
    }
    case DataType::UINT64:
    {
        result = serial::read_uint64(value, expected_identity.data_size);
        break;
    }
    case DataType::FLOAT32:
    {
        result = serial::read_float32(value, expected_identity.data_size);
        break;
    }
    case DataType::FLOAT64:
    {
        result = serial::read_float64(value, expected_identity.data_size);
        break;
    }
    case DataType::STRING:
    {
        result = serial::read_utf8(value, expected_identity.data_size);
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
    RecordIdentity identity) const
{

    const size_t record_size = identity.key_size + identity.data_size;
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
    serial::write_utf8(buffer, identity.key_size, key);

    uint8_t *value = buffer + identity.key_size;

    // Write value.
    std::visit(
        [&](const auto &item)
        {
            using T = std::decay_t<decltype(item)>;

            if constexpr (std::is_same_v<T, bool>)
            {
                serial::write_uint8(value, identity.data_size, item ? 1 : 0);
            }
            else if constexpr (std::is_same_v<T, int8_t>)
            {
                serial::write_int8(value, identity.data_size, item);
            }
            else if constexpr (std::is_same_v<T, int16_t>)
            {
                serial::write_int16(value, identity.data_size, item);
            }
            else if constexpr (std::is_same_v<T, int32_t>)
            {
                serial::write_int32(value, identity.data_size, item);
            }
            else if constexpr (std::is_same_v<T, int64_t>)
            {
                serial::write_int64(value, identity.data_size, item);
            }
            else if constexpr (std::is_same_v<T, uint8_t>)
            {
                serial::write_uint8(value, identity.data_size, item);
            }
            else if constexpr (std::is_same_v<T, uint16_t>)
            {
                serial::write_uint16(value, identity.data_size, item);
            }
            else if constexpr (std::is_same_v<T, uint32_t>)
            {
                serial::write_uint32(value, identity.data_size, item);
            }
            else if constexpr (std::is_same_v<T, uint64_t>)
            {
                serial::write_uint64(value, identity.data_size, item);
            }
            else if constexpr (std::is_same_v<T, float>)
            {
                serial::write_float32(value, identity.data_size, item);
            }
            else if constexpr (std::is_same_v<T, double>)
            {
                serial::write_float64(value, identity.data_size, item);
            }
            else if constexpr (std::is_same_v<T, std::string>)
            {
                serial::write_utf8(value, identity.data_size, item);
            }
        },
        data);

    // Calculate CRC32 over key and data.
    const Checksum checksum =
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