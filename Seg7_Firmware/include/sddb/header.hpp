
#pragma once

#include <cstdint>
#include <cstddef>
#include <type_traits>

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
     * @brief Database format identification number.
     *
     * Used to identify a file as a valid SDDB database.
     */
    using MagicNumber = uint32_t;

    /**
     * @brief Database format version number.
     *
     * Used to determine whether the database format is supported
     * by the current implementation.
     */
    using VersionNumber = uint8_t;

    /**
     * @brief Width of a record key, in bytes.
     */
    using KeyWidth = uint16_t;

    /**
     * @brief Width of a record's data field, in bytes.
     */
    using DataWidth = uint16_t;

    /**
     * @brief Number of records stored in the database.
     */
    using RecordIndex = uint32_t;

    /**
     * @brief CRC32 checksum value.
     *
     * Used to verify the integrity of the database header.
     */
    using Checksum = uint32_t;

    /**
     * @brief All data types supported by the SDDB schema.
     *
     * Identifies the type of data stored in each database record.
     */
    enum class DataType : uint8_t
    {
        BOOL = 0,   ///< Boolean data.
        INT = 1,    ///< Integer data.
        FLOAT = 2,  ///< Floating-point data.
        STRING = 3  ///< String data.
    };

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
    struct SDDBHeader
    {
        /**
         * @brief Expected magic number identifying an SDDB file.
         */
        static const MagicNumber MAGIC_NUMBER = 0xDEADC0DE;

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
        static const size_t KEY_WIDTH_OFFSET = 6;

        /// @brief Byte offset of the data width field.
        static const size_t DATA_WIDTH_OFFSET = 8;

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
        KeyWidth key_width;

        /**
         * @brief Width of each record's data field, in bytes.
         *
         * Must be greater than zero.
         */
        DataWidth data_width;

        /**
         * @brief Number of records stored in the database.
         */
        RecordIndex number_of_records;

        /**
         * @brief CRC32 checksum of the serialized header.
         *
         * Calculated over all header fields preceding this field.
         * Used to detect accidental corruption of header metadata.
         */
        Checksum header_checksum;

        /**
         * @brief Calculates the CRC32 checksum of the header.
         *
         * Serializes the header fields preceding the checksum
         * into a temporary buffer using little-endian byte order
         * and calculates their CRC32 checksum.
         *
         * The current value of header_checksum is not included
         * in the calculation.
         *
         * @return Calculated CRC32 checksum.
         */
        Checksum calculate_checksum() const;

        /**
         * @brief Recalculates and updates the header checksum.
         *
         * Assigns the result of calculate_checksum() to
         * header_checksum.
         */
        void update_checksum();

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
         * @return A populated and validated SDDBHeader instance.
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
        static SDDBHeader read(const uint8_t *data, size_t size);

        /**
         * @brief Serializes the header into a buffer.
         *
         * Writes all header fields into the supplied buffer using
         * their predefined offsets and little-endian byte order.
         *
         * The existing header_checksum value is written as-is.
         * This method does not automatically recalculate the
         * checksum.
         *
         * @param data Pointer to the destination buffer.
         * @param size Size of the destination buffer, in bytes.
         *
         * @throws std::out_of_range If data is null or the buffer
         *                           is smaller than HEADER_SIZE.
         *
         * @note Call update_checksum() before this method if the
         * header fields have been modified and the checksum needs
         * to be recalculated. Alternatively, use write_with_checksum().
         */
        void write(uint8_t *data, size_t size) const;

        /**
         * @brief Recalculates the checksum and serializes the header.
         *
         * Updates header_checksum using update_checksum() before
         * serializing the header into the supplied buffer.
         *
         * @param data Pointer to the destination buffer.
         * @param size Size of the destination buffer, in bytes.
         *
         * @throws std::out_of_range If data is null or the buffer
         *                           is smaller than HEADER_SIZE.
         *
         * @note This is the recommended method when writing a header
         * whose fields may have been modified.
         */
        void write_with_checksum(uint8_t *data, size_t size);
    };

    /**
     * @brief Ensures SDDBHeader has standard layout.
     *
     * Guarantees that SDDBHeader satisfies the C++ standard-layout
     * requirements, making its member layout suitable for the
     * intended serialization implementation.
     */
    static_assert(std::is_standard_layout_v<SDDBHeader>);

} // namespace sddb
