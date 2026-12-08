#include "serial.hpp"

namespace sddb
{
    /**
     * @brief Database format identification number.
     */
    using MagicNumber = uint32_t;

    constexpr size_t MAGIC_NUMBER_SIZE = serial::UINT32_SIZE;

    /**
     * @brief Database format version number.
     *
     * Used to determine whether the database format is supported
     * by the current implementation.
     */
    using VersionNumber = uint8_t;

    constexpr size_t VERSION_NUMBER_SIZE = serial::UINT8_SIZE;

    /**
     * @brief Width of a record key, in bytes.
     */
    using KeySize = uint16_t;

    constexpr size_t KEYSIZE_NUMBER_SIZE = serial::UINT16_SIZE;

    /**
     * @brief Width of a record's data field, in bytes.
     */
    using DataSize = uint16_t;

    constexpr size_t DATASIZE_NUMBER_SIZE = serial::UINT16_SIZE;

    /**
     * @brief Number of records stored in the database.
     */
    using RecordFileIndex = uint32_t;

    constexpr size_t RECORD_FILE_INDEX_SIZE = serial::UINT32_SIZE;

    /**
     * @brief CRC32 checksum value.
     *
     * Used to verify the integrity of the database header.
     */
    using Checksum = uint32_t;

    constexpr size_t CHECKSUM_SIZE = serial::UINT32_SIZE;

    /**
     * @brief All data types supported by the SDDB schema.
     *
     * Identifies the type of data stored in each database record.
     */
    enum class DataType : uint8_t
    {
        BOOL = 0,

        INT8,
        INT16,
        INT32,
        INT64,

        UINT8,
        UINT16,
        UINT32,
        UINT64,

        FLOAT32,
        FLOAT64,

        STRING
    };

} // namespace sddb


using namespace sddb;

struct SDDBConfig
{
    VersionNumber format_version;
    KeySize key_size;
    DataSize string_size;

    DataSize SDDBConfig::get_size_of_type(DataType type) const;
};

DataSize SDDBConfig::get_size_of_type(DataType type) const // TODO: Move elsewhere
{
    switch (type)
    {
    case DataType::BOOL:
        return serial::BOOL_SIZE;

    case DataType::INT8:
        return serial::INT8_SIZE;

    case DataType::INT16:
        return serial::INT16_SIZE;

    case DataType::INT32:
        return serial::INT32_SIZE;

    case DataType::INT64:
        return serial::INT64_SIZE;

    case DataType::UINT8:
        return serial::UINT8_SIZE;

    case DataType::UINT16:
        return serial::UINT16_SIZE;

    case DataType::UINT32:
        return serial::UINT32_SIZE;

    case DataType::UINT64:
        return serial::UINT64_SIZE;

    case DataType::FLOAT32:
        return serial::FLOAT32_SIZE;

    case DataType::FLOAT64:
        return serial::FLOAT64_SIZE;

    case DataType::STRING:
        return string_size;

    default:
        return 0;
    }
}