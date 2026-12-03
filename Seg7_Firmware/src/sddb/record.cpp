
#include "sddb/record.hpp"
#include "sddb/serial.hpp"

#include <stdexcept>
#include <type_traits>
#include <utility>

using namespace sddb;

Record Record::read(
    const uint8_t *buffer,
    size_t size,
    DataType expected_type,
    KeyWidth k_width,
    DataWidth d_width)
{
    const size_t key_size = static_cast<size_t>(k_width);
    const size_t data_size = static_cast<size_t>(d_width);

    if (!buffer || size < key_size + data_size)
        throw std::out_of_range("read_record: buffer too small");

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

    if (!buffer || size < key_size + data_size)
        throw std::out_of_range("write_record: buffer too small");

    // Write key.
    serial::write_utf8(buffer, key_size, key);

    uint8_t *value = buffer + key_size;

    // Write value based on variant type.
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
}
