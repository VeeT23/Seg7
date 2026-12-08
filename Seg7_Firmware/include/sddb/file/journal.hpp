
#pragma once

#include "serial.hpp"
#include "record.hpp"
#include "schema.hpp"

/**
 * @brief SD Database (SDDB) storage format.
 *
 * Provides the data structures and definitions used to describe
 * the binary storage format of an SDDB file.
 *
 * All multi-byte values are serialized in little-endian byte order.
 */
namespace sddb
{

    /**
     * @brief Database journaling structure.
     *
     * Represents a journal entry used to track an in-progress database
     * operation. The journal is serialized immediately after the SDDB
     * file header.
     *
     * The journal contains the operation state, the affected record
     * index, the record identity, and the record payload.
     *
     * A CRC32 checksum is appended to the serialized journal to detect
     * data corruption.
     *
     * @note All multi-byte fields are serialized in little-endian
     *       byte order.
     *
     * @par Serialized Layout
     * | Field         | Offset                  | Size                  |
     * |---------------|-------------------------|-----------------------|
     * | Magic Number  | MAGIC_NUMBER_OFFSET     | 4 bytes               |
     * | Version       | VERSION_OFFSET          | 1 byte                |
     * | Write State   | WRITESTATE_OFFSET       | 1 byte                |
     * | Payload Index | PAYLOAD_INDEX_OFFSET    | 4 bytes               |
     * | Payload       | PAYLOAD_OFFSET          | Identity-dependent    |
     * | Checksum      | After payload           | CHECKSUM_SIZE         |
     */
    class Journal
    {
    public:

        /**
         * @brief Byte offset of the journal magic number.
         *
         * Identifies the beginning of the serialized journal.
         */
        static const size_t MAGIC_NUMBER_OFFSET = 0;

        /**
         * @brief Byte offset of the journal format version.
         */
        static const size_t VERSION_OFFSET = 4;

        /**
         * @brief Byte offset of the write state field.
         */
        static const size_t WRITESTATE_OFFSET = 5;

        /**
         * @brief Byte offset of the record payload index.
         */
        static const size_t PAYLOAD_INDEX_OFFSET = 6;

        /**
         * @brief Byte offset of the record payload.
         *
         * The payload immediately follows the fixed-size journal header.
         */
        static const size_t PAYLOAD_OFFSET = 10;

        /**
         * @brief Describes the database operation recorded in the journal.
         *
         * The write state indicates which operation is currently being
         * processed or whether the journal is idle.
         */
        enum class WriteState : uint8_t
        {
            /** @brief No database operation is currently in progress. */
            IDLE = 0,

            /** @brief A record insertion operation is in progress. */
            INSERT = 1,

            /** @brief A record update operation is in progress. */
            UPDATE = 2,

            /** @brief A record deletion operation is in progress. */
            DELETE = 3
        };

        /**
         * @brief Size of the serialized write state field in bytes.
         */
        static const size_t WRITESTATE_SIZE = serial::UINT8_SIZE;

        /**
         * @brief Magic number identifying an SDDB journal.
         *
         * Its serialized representation corresponds to the ASCII
         * characters "SDDJ".
         */
        static const MagicNumber MAGIC_NUMBER = 0x5344444A;

        /**
         * @brief Current journal format version.
         *
         * Used to identify and validate the journal serialization format.
         */
        static const VersionNumber VERSION = 0;

        /**
         * @brief Calculates the serialized size of a journal entry.
         *
         * The total size consists of the fixed-size journal header,
         * the record identity-dependent payload, and the CRC32 checksum.
         *
         * @param identity Record identity describing the payload format.
         *
         * @return Total serialized journal size in bytes.
         */
        static size_t get_journal_size(const RecordIdentity identity);

        /**
         * @brief Calculates the serialized size of a journal entry.
         *
         * The total size consists of the fixed-size journal header,
         * the record identity-dependent payload, and the CRC32 checksum.
         *
         * @return Total serialized journal size in bytes.
         */
        size_t size() const;

        /**
         * @brief Sets the current journal write state.
         *
         * @param new_state New operation state to store in the journal.
         */
        void set_state(const WriteState new_state);

        WriteState get_state() const { return state; }

        /**
         * @brief Sets the record payload and its associated file index.
         *
         * Stores the record data and the index identifying its location
         * in the database file.
         *
         * @param new_payload Record data to store in the journal.
         * @param index File index associated with the record payload.
         */
        void set_payload(const Record new_payload, const RecordFileIndex index);

        /**
         * @brief Sets the identity of the record associated with the journal.
         *
         * The record identity determines the expected payload format
         * and serialized payload size.
         *
         * @param new_identity Record identity to associate with the journal.
         */
        void set_identity(const RecordIdentity new_identity);

        /**
         * @brief Resets the journal to its idle state.
         *
         * Sets the write state to IDLE, resets the payload index to zero,
         * and clears the stored record payload.
         *
         * The record identity is not modified.
         */
        void clear();

        /**
         * @brief Deserializes and validates a journal entry.
         *
         * Reads a journal from the provided byte buffer and validates
         * its magic number, format version, write state, and CRC32 checksum.
         *
         * The payload is deserialized using the supplied expected record
         * identity.
         *
         * @param data Pointer to the serialized journal data.
         * @param size Size of the available buffer in bytes.
         * @param expected_identity Record identity expected for the payload.
         *
         * @return A Journal instance populated with the deserialized data.
         *
         * @throws std::out_of_range If the buffer is null or smaller than
         *                           the expected serialized journal size.
         * @throws std::runtime_error If the magic number is invalid,
         *                            the version is unsupported, the write
         *                            state is invalid, or the checksum
         *                            does not match.
         */
        static Journal read(
            const uint8_t *data,
            size_t size,
            const RecordIdentity expected_identity);

        /**
         * @brief Serializes the journal into a byte buffer.
         *
         * Writes the journal header, write state, payload index, record
         * payload, and CRC32 checksum into the provided buffer.
         *
         * The checksum is calculated over all serialized journal bytes
         * preceding the checksum field.
         *
         * @param data Pointer to the destination buffer.
         * @param size Size of the destination buffer in bytes.
         *
         * @throws std::out_of_range If the buffer is null or smaller than
         *                           the expected serialized journal size.
         * @throws std::runtime_error If the write state contains an
         *                            unsupported value.
         */
        void write(uint8_t *data, size_t size) const;

    private:

        /**
         * @brief Current database operation state.
         *
         * Set to IDLE when no operation is in progress.
         */
        WriteState state = WriteState::IDLE;

        /**
         * @brief Identity describing the record associated with the journal.
         *
         * Determines the record payload's structure and serialized size.
         */
        RecordIdentity identity;

        /**
         * @brief Record payload stored in the journal.
         *
         * Contains the record data associated with the pending operation.
         */
        Record payload;

        /**
         * @brief File index associated with the record payload.
         *
         * Identifies the record's position in the database file.
         */
        RecordFileIndex payload_index;
    };

} // namespace sddb
