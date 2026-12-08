#pragma once

#include <cstdint>
#include <cstddef>
#include <type_traits>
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
     * @brief Represents the header of an SDDB database.
     *
     * The header contains metadata required to interpret the
     * database contents, including the format version, record
     * data type, key width, data width, and record count.
     *
     * The header is serialized into a fixed-size binary structure
     * of 18 bytes using little-endian byte order.
     *
     * Binary layout:
     *
     * | Field              | Offset | Size |
     * |--------------------|--------|------|
     * | Magic number       | 0      | 4    |
     * | Version            | 4      | 1    |
     * | Data type          | 5      | 1    |
     * | Key width          | 6      | 2    |
     * | Data width         | 8      | 2    |
     * | Number of records  | 10     | 4    |
     * | Header checksum    | 14     | 4    |
     *
     * The checksum is calculated over the first 14 bytes of the
     * serialized header, excluding the checksum field itself.
     */
    class Header
    {
    public:
        /**
         * @brief Expected magic number identifying an SDDB file.
         */
        static const MagicNumber MAGIC_NUMBER = 0x5344444A; // SDDB

        /**
         * @brief Current supported database format version.
         */
        static const VersionNumber VERSION = 0;

        /// @brief Byte offset of the magic number field.
        static const size_t MAGIC_NUMBER_OFFSET = 0;

        /// @brief Byte offset of the version field.
        static const size_t VERSION_OFFSET = 4;

        /// @brief Byte offset of the data type field.
        static const size_t DATA_TYPE_OFFSET = 5;

        /// @brief Byte offset of the key width field.
        static const size_t KEY_SIZE_OFFSET = 6;

        /// @brief Byte offset of the data width field.
        static const size_t DATA_SIZE_OFFSET = 8;

        /// @brief Byte offset of the record count field.
        static const size_t NUMBER_OF_RECORDS_OFFSET = 10;

        /// @brief Byte offset of the header checksum field.
        static const size_t HEADER_CHECKSUM_OFFSET = 14;

        /**
         * @brief Total serialized header size, in bytes.
         */
        static const size_t HEADER_SIZE = 18;

        /**
         * @brief Database identification number.
         *
         * Must match MAGIC_NUMBER when reading a database.
         */
        MagicNumber magic_number;

        /**
         * @brief Database format version.
         *
         * Must match VERSION for the current implementation
         * to support the database.
         */
        VersionNumber version;

        /**
         * @brief Data type used by the database records.
         *
         * Must contain a valid DataType enumeration value.
         */
        DataType data_type;

        /**
         * @brief Width of each record key, in bytes.
         *
         * Must be greater than zero.
         */
        KeySize key_size;

        /**
         * @brief Width of each record's data field, in bytes.
         *
         * Must be greater than zero.
         */
        DataSize data_size;

        /**
         * @brief Number of records stored in the database.
         */
        RecordFileIndex number_of_records;

        /**
         * @brief Calculates the CRC32 checksum of the header.
         *
         * Serializes the header fields preceding the checksum
         * into a temporary buffer using little-endian byte order
         * and calculates their CRC32 checksum.
         *
         * @return Calculated CRC32 checksum.
         */
        Checksum calculate_checksum() const;

        /**
         * @brief Reads and validates an SDDB header from a buffer.
         *
         * Deserializes the header fields from the supplied buffer
         * and validates the magic number, format version, data type,
         * key width, data width, and CRC32 checksum.
         *
         * All multi-byte values are interpreted as little-endian.
         *
         * @param data Pointer to the serialized header buffer.
         * @param size Size of the supplied buffer, in bytes.
         *
         * @return A populated and validated Header instance.
         *
         * @throws std::out_of_range If data is null or the buffer
         *                           is smaller than HEADER_SIZE.
         * @throws std::runtime_error If the magic number is invalid,
         *                            the version is unsupported,
         *                            the data type is invalid,
         *                            a field width is zero, or the
         *                            checksum does not match.
         *
         * @note This method validates that the data type is a valid
         * enumeration value. It does not validate whether the type
         * matches any external schema expectation.
         */
        static Header read(const uint8_t *data, size_t size);

        /**
         * @brief Serializes the header into a buffer.
         *
         * Writes all header fields into the supplied buffer using
         * their predefined offsets and little-endian byte order.
         * 
         * Updates the checksum.
         *
         * @param data Pointer to the destination buffer.
         * @param size Size of the destination buffer, in bytes.
         *
         * @throws std::out_of_range If data is null or the buffer
         *                           is smaller than HEADER_SIZE.
         */
        void write(uint8_t *data, size_t size) const;
    };

} // namespace sddb
