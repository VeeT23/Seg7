#include "sddb/file/journal.hpp"

#include <stdexcept>
#include <CRC32.h>

using namespace sddb;

size_t Journal::get_journal_size(const RecordIdentity identity)
{
    return PAYLOAD_OFFSET +
           identity.get_size() +
           CHECKSUM_SIZE;
}

size_t Journal::size() const
{
    return PAYLOAD_OFFSET +
           identity.get_size() +
           CHECKSUM_SIZE;
}

void Journal::set_state(const WriteState new_state)
{
    state = new_state;
}

void Journal::set_payload(const Record new_payload, const RecordFileIndex index)
{
    payload = new_payload;
    payload_index = index;
}

void Journal::set_identity(const RecordIdentity new_identity)
{
    identity = new_identity;
}

void Journal::clear()
{
    state = WriteState::IDLE;
    payload_index = 0;
    payload = Record{};
}

Journal Journal::read(
    const uint8_t *data,
    size_t size,
    const RecordIdentity expected_identity)
{
    if (!data || size < get_journal_size(expected_identity))
        throw std::out_of_range("read_journal: buffer too small");

    Journal journal{};

    // Read and validate magic number.
    const MagicNumber magic_number =
        serial::read_uint32(data + MAGIC_NUMBER_OFFSET, 4);

    if (magic_number != MAGIC_NUMBER)
        throw std::runtime_error("read_journal: invalid magic number");

    // Read and validate version.
    const VersionNumber version =
        serial::read_uint8(data + VERSION_OFFSET, 1);

    if (version != VERSION)
        throw std::runtime_error("read_journal: unsupported version");

    // Read and validate write state.
    const uint8_t raw_state =
        serial::read_uint8(data + WRITESTATE_OFFSET, WRITESTATE_SIZE);

    if (raw_state > static_cast<uint8_t>(WriteState::DELETE))
        throw std::runtime_error("read_journal: invalid write state");

    journal.state = static_cast<WriteState>(raw_state);

    journal.payload_index =
        serial::read_uint32(data + PAYLOAD_INDEX_OFFSET, 4);

    journal.payload = Record::read(
        data + PAYLOAD_OFFSET,
        size - PAYLOAD_OFFSET,
        expected_identity);

    const size_t CHECKSUM_OFFSET = PAYLOAD_OFFSET + expected_identity.get_size();

    // Read checksum.
    const Checksum actual_checksum =
        serial::read_uint32(data + CHECKSUM_OFFSET, 4);

    // Calculate checksum over all preceding journal contents.
    CRC32 crc;
    crc.update(data, CHECKSUM_OFFSET);

    const Checksum calculated_checksum = crc.finalize();

    if (calculated_checksum != actual_checksum)
        throw std::runtime_error("read_journal: checksum mismatch");

    return journal;
}

void Journal::write(uint8_t *data, size_t size) const
{
    if (!data || size < get_journal_size(identity))
        throw std::out_of_range("write_journal: buffer too small");

    if (static_cast<uint8_t>(state) >
        static_cast<uint8_t>(WriteState::DELETE))
    {
        throw std::runtime_error("write_journal: invalid write state");
    }

    // Serialize magic number.
    serial::write_uint32(
        data + MAGIC_NUMBER_OFFSET,
        4,
        MAGIC_NUMBER);

    // Serialize version.
    serial::write_uint8(
        data + VERSION_OFFSET,
        1,
        VERSION);

    // Serialize write state.
    serial::write_uint8(
        data + WRITESTATE_OFFSET,
        WRITESTATE_SIZE,
        static_cast<uint8_t>(state));

    // Serialize payload index.
    serial::write_uint32(
        data + PAYLOAD_INDEX_OFFSET,
        4,
        payload_index);

    // Serialize payload.
    payload.write(
        data + PAYLOAD_OFFSET,
        size - PAYLOAD_OFFSET, identity);

    const size_t CHECKSUM_OFFSET = PAYLOAD_OFFSET + identity.get_size();

    // Calculate and serialize checksum.
    CRC32 crc;
    crc.update(data, CHECKSUM_OFFSET);

    const Checksum calculated_checksum = crc.finalize();

    serial::write_uint32(
        data + CHECKSUM_OFFSET,
        4,
        calculated_checksum);
}