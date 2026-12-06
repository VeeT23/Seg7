#pragma once

#include <cstdint>
#include <string>
#include <variant>

#include "header.hpp"

namespace sddb
{

    using RecordKey = std::string;

    /**
     * @brief Represents the supported data types stored in a record.
     *
     * A record value can hold one of the following types:
     * - bool
     * - int32_t
     * - float
     * - std::string
     */
    using RecordData = std::variant<bool, int32_t, float, std::string>;

    /**
     * @brief Gets the width of a datatype
     *
     * @param type The datatype
     *
     * @returns Width in bytes
     */
    DataWidth get_width_of_type(const DataType type);

    /**
     * @brief Represents a key-value record.
     *
     * A Record consists of a string key and an associated value.
     * The value is stored as a RecordData variant, allowing multiple
     * supported data types.
     *
     * Records can be serialized into a byte buffer and reconstructed
     * from a serialized representation.
     * Corruption detection is handled with a CRC32 checksum covering both key and value.
     */
    struct Record
    {
        /**
         * @brief The key identifying the record.
         */
        RecordKey key;

        /**
         * @brief The value associated with the record's key.
         *
         * Can contain a bool, int32_t, float, or std::string.
         */
        RecordData data;

        /**
         * @brief Deserializes a record from a byte buffer.
         *
         * Reads the key and value from the provided buffer using the
         * specified key and data widths. Validates the checksum.
         *
         * The value type is determined by expected_type.
         *
         * @param buffer Pointer to the buffer containing the serialized record.
         * @param size Size of the buffer in bytes.
         * @param expected_type Expected data type of the record value.
         * @param k_width Width of the serialized key in bytes.
         * @param d_width Width of the serialized value in bytes.
         *
         * @return A Record containing the deserialized key and value.
         *
         * @throws std::out_of_range If the buffer is null or too small
         *         to contain the record.
         * @throws std::invalid_argument If the data type is unsupported
         *         or the specified data width is invalid.
         * @throws std::runtime_error If the checksum does not match.
         */
        static Record read(
            const uint8_t *buffer,
            size_t size,
            DataType expected_type,
            KeyWidth k_width,
            DataWidth d_width);

        /**
         * @brief Serializes the record into a byte buffer.
         *
         * Writes the record's key followed by its value into the
         * provided buffer. The serialization format and field widths
         * are determined by k_width and d_width.
         *
         * The value is serialized according to the active type
         * held by the data variant.
         *
         * @param buffer Pointer to the destination buffer.
         * @param size Size of the destination buffer in bytes.
         * @param k_width Width allocated for the key in bytes.
         * @param d_width Width allocated for the value in bytes.
         * The CRC32 is calculated over the key and data bytes.
         *
         * @throws std::invalid_argument If the active data type requires
         *         a different width than the specified data width.
         */
        void write(
            uint8_t *buffer,
            size_t size,
            KeyWidth k_width,
            DataWidth d_width) const;

        /**
         * @brief Checks whether the record is empty by checking if it has a key.
         * 
         * @returns True if empty.
         */
        bool is_empty() const;

        /**
         * @brief Gets the width of a record based on its size parameters.
         *
         * @param k_width The key width in bytes.
         * @param d_width The data width in bytes.
         *
         * @returns Width in bytes.
         */
        static size_t get_width(
            const KeyWidth k_width,
            const DataWidth d_width);
    };

} // namespace sddb