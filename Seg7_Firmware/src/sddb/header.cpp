#include "sddb/header.hpp"

#include <stdexcept>
#include <CRC32.h>
#include "sddb/serializer.hpp"

using namespace sddb;

Checksum SDDBHeader::calculate_checksum() const
{
    uint8_t buffer[HEADER_CHECKSUM_OFFSET]{};

    serial::write_uint32(buffer + MAGIC_NUMBER_OFFSET, magic_number, 4);
    serial::write_uint8(buffer + VERSION_OFFSET, version, 1);
    serial::write_uint8(buffer + DATA_TYPE_OFFSET,
                        static_cast<uint8_t>(data_type), 1);
    serial::write_uint16(buffer + KEY_WIDTH_OFFSET, key_width, 2);
    serial::write_uint16(buffer + DATA_WIDTH_OFFSET, data_width, 2);
    serial::write_uint32(buffer + NUMBER_OF_RECORDS_OFFSET,
                         number_of_records, 4);

    CRC32 crc;
    crc.update(buffer, sizeof(buffer));

    return crc.finalize();
}

void SDDBHeader::update_checksum()
{
    header_checksum = calculate_checksum();
}

void SDDBHeader::write_with_checksum(uint8_t *data, size_t size)
{
    update_checksum();
    write(data, size);
}

SDDBHeader SDDBHeader::read(const uint8_t *data, size_t size)
{
    if (!data || size < HEADER_SIZE)
        throw std::out_of_range("read_header: buffer too small");

    SDDBHeader header{};

    header.magic_number =
        serial::read_uint32(data + MAGIC_NUMBER_OFFSET, 4);

    // Validate magic number before interpreting the rest.
    if (header.magic_number != MAGIC_NUMBER)
        throw std::runtime_error("read_header: invalid magic number");

    header.version =
        serial::read_uint8(data + VERSION_OFFSET, 1);

    // Reject unsupported versions.
    if (header.version != VERSION)
        throw std::runtime_error("read_header: unsupported version");

    const uint8_t raw_data_type =
        serial::read_uint8(data + DATA_TYPE_OFFSET, 1);

    // Only validate if the data type is a valid value, not if the type matches what is expected.
    // The header's only responsibility is ensuring the validity of the header itself.
    if (raw_data_type > static_cast<uint8_t>(DataType::STRING))
        throw std::runtime_error("read_header: invalid data type");

    header.data_type = static_cast<DataType>(raw_data_type);

    header.key_width =
        serial::read_uint16(data + KEY_WIDTH_OFFSET, 2);

    if (header.key_width == 0)
        throw std::runtime_error("read_header: invalid key width");

    header.data_width =
        serial::read_uint16(data + DATA_WIDTH_OFFSET, 2);

    if (header.data_width == 0)
        throw std::runtime_error("read_header: invalid data width");

    header.number_of_records =
        serial::read_uint32(data + NUMBER_OF_RECORDS_OFFSET, 4);

    header.header_checksum =
        serial::read_uint32(data + HEADER_CHECKSUM_OFFSET, 4);

    // Calculate checksum over the header contents preceding the checksum.
    CRC32 crc;
    crc.update(data, HEADER_CHECKSUM_OFFSET);

    const Checksum calculated_checksum = crc.finalize();

    if (calculated_checksum != header.header_checksum)
        throw std::runtime_error("read_header: checksum mismatch");

    return header;
}

void SDDBHeader::write(uint8_t *data, size_t size) const
{
    if (!data || size < HEADER_SIZE)
        throw std::out_of_range("write_header: buffer too small");

    // Serialize header fields (little-endian).
    // Param order: uint8_t *data, size_t size, uint32_t value
    serial::write_uint32(
        const_cast<uint8_t *>(data) + MAGIC_NUMBER_OFFSET,
        4,
        magic_number);

    serial::write_uint8(
        const_cast<uint8_t *>(data) + VERSION_OFFSET,
        1,
        version);

    serial::write_uint8(
        const_cast<uint8_t *>(data) + DATA_TYPE_OFFSET,
        1,
        static_cast<uint8_t>(data_type));

    serial::write_uint16(
        const_cast<uint8_t *>(data) + KEY_WIDTH_OFFSET,
        2,
        key_width);

    serial::write_uint16(
        const_cast<uint8_t *>(data) + DATA_WIDTH_OFFSET,
        2,
        data_width);

    serial::write_uint32(
        const_cast<uint8_t *>(data) + NUMBER_OF_RECORDS_OFFSET,
        4,
        number_of_records);

    serial::write_uint32(
        const_cast<uint8_t *>(data) + HEADER_CHECKSUM_OFFSET,
        4,
        header_checksum);
}