
#pragma once

#include <cstdint>
#include <cstddef>
#include <string>
#include <string_view>
#include <stdexcept>

namespace sddb::serial
{
    /**
     * @brief Reads a 32-bit unsigned integer from a byte buffer.
     *
     * The integer is expected to be stored in little-endian byte order.
     *
     * @param data Pointer to the source byte buffer.
     * @param size Size of the source buffer in bytes.
     *
     * @return The decoded 32-bit unsigned integer.
     *
     * @throws std::out_of_range If data is null or the buffer contains
     *         fewer than 4 bytes.
     */
    uint32_t read_uint32(const uint8_t* data, size_t size);

    /**
     * @brief Writes a 32-bit unsigned integer into a byte buffer.
     *
     * The integer is serialized in little-endian byte order.
     *
     * @param data Pointer to the destination byte buffer.
     * @param size Size of the destination buffer in bytes.
     * @param value The unsigned integer to serialize.
     *
     * @throws std::out_of_range If data is null or the buffer contains
     *         fewer than 4 bytes.
     */
    void write_uint32(uint8_t* data, size_t size, uint32_t value);

    /**
     * @brief Reads a 32-bit signed integer from a byte buffer.
     *
     * The integer is expected to be stored in little-endian byte order.
     *
     * @param data Pointer to the source byte buffer.
     * @param size Size of the source buffer in bytes.
     *
     * @return The decoded 32-bit signed integer.
     *
     * @throws std::out_of_range If data is null or the buffer contains
     *         fewer than 4 bytes.
     */
    int32_t read_int32(const uint8_t* data, size_t size);

    /**
     * @brief Writes a 32-bit signed integer into a byte buffer.
     *
     * The integer is serialized in little-endian byte order.
     *
     * @param data Pointer to the destination byte buffer.
     * @param size Size of the destination buffer in bytes.
     * @param value The signed integer to serialize.
     *
     * @throws std::out_of_range If data is null or the buffer contains
     *         fewer than 4 bytes.
     */
    void write_int32(uint8_t* data, size_t size, int32_t value);

    /**
     * @brief Reads a 16-bit unsigned integer from a byte buffer.
     *
     * The integer is expected to be stored in little-endian byte order.
     *
     * @param data Pointer to the source byte buffer.
     * @param size Size of the source buffer in bytes.
     *
     * @return The decoded 16-bit unsigned integer.
     *
     * @throws std::out_of_range If data is null or the buffer contains
     *         fewer than 2 bytes.
     */
    uint16_t read_uint16(const uint8_t* data, size_t size);

    /**
     * @brief Writes a 16-bit unsigned integer into a byte buffer.
     *
     * The integer is serialized in little-endian byte order.
     *
     * @param data Pointer to the destination byte buffer.
     * @param size Size of the destination buffer in bytes.
     * @param value The unsigned integer to serialize.
     *
     * @throws std::out_of_range If data is null or the buffer contains
     *         fewer than 2 bytes.
     */
    void write_uint16(uint8_t* data, size_t size, uint16_t value);

    /**
     * @brief Reads a single unsigned byte from a byte buffer.
     *
     * @param data Pointer to the source byte buffer.
     * @param size Size of the source buffer in bytes.
     *
     * @return The decoded 8-bit unsigned integer.
     *
     * @throws std::out_of_range If data is null or the buffer contains
     *         fewer than 1 byte.
     */
    uint8_t read_uint8(const uint8_t* data, size_t size);

    /**
     * @brief Writes a single unsigned byte into a byte buffer.
     *
     * @param data Pointer to the destination byte buffer.
     * @param size Size of the destination buffer in bytes.
     * @param value The byte to serialize.
     *
     * @throws std::out_of_range If data is null or the buffer contains
     *         fewer than 1 byte.
     */
    void write_uint8(uint8_t* data, size_t size, uint8_t value);

    /**
     * @brief Reads a null-terminated or fixed-length UTF-8 string from a byte buffer.
     *
     * Reading stops at the first null terminator or when the end of the
     * buffer is reached, whichever comes first.
     *
     * The returned string does not include the null terminator.
     *
     * @param data Pointer to the source byte buffer.
     * @param size Maximum number of bytes to read.
     *
     * @return The decoded string.
     *
     * @throws std::out_of_range If data is null and size is non-zero.
     */
    std::string read_utf8(const uint8_t* data, size_t size);

    /**
     * @brief Writes a UTF-8 string into a fixed-size byte buffer.
     *
     * The string bytes are copied directly into the destination buffer.
     * If zero padding is enabled, the remaining buffer space is filled
     * with null bytes.
     *
     * The string is not truncated. Its size must not exceed the
     * destination buffer capacity.
     *
     * @param data Pointer to the destination byte buffer.
     * @param size Size of the destination buffer in bytes.
     * @param value UTF-8 string to serialize.
     * @param zero_pad Whether to fill unused buffer space with null bytes.
     *                 Defaults to true.
     *
     * @throws std::out_of_range If data is null and size is non-zero,
     *         or if the string exceeds the destination buffer capacity.
     */
    void write_utf8(
        uint8_t* data,
        size_t size,
        std::string_view value,
        bool zero_pad = true
    );

    /**
     * @brief Reads a 32-bit IEEE-754 floating-point value from a byte buffer.
     *
     * The floating-point value is expected to be stored in little-endian
     * byte order.
     *
     * The implementation requires the platform to support IEEE-754
     * floating-point representation.
     *
     * @param data Pointer to the source byte buffer.
     * @param size Size of the source buffer in bytes.
     *
     * @return The decoded floating-point value.
     *
     * @throws std::out_of_range If data is null or the buffer contains
     *         fewer than sizeof(float) bytes.
     */
    float read_ieee754(const uint8_t* data, size_t size);

    /**
     * @brief Writes a 32-bit IEEE-754 floating-point value into a byte buffer.
     *
     * The floating-point value is serialized in little-endian byte order.
     *
     * The implementation requires the platform to support IEEE-754
     * floating-point representation.
     *
     * @param data Pointer to the destination byte buffer.
     * @param size Size of the destination buffer in bytes.
     * @param value The floating-point value to serialize.
     *
     * @throws std::out_of_range If data is null or the buffer contains
     *         fewer than sizeof(float) bytes.
     */
    void write_ieee754(uint8_t* data, size_t size, float value);

} // namespace sddb::serial
