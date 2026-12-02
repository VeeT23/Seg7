#pragma once

#include <SD.h>
#include <string>
#include <unordered_map>
#include <type_traits>
#include <cstdint>
#include <CRC32.h>

#include "serializer.hpp"

/* Storage format in binary, data is stored little-endian
[MAGIC_NUMBER]        - 4 bytes
[VERSION]             - 1 byte
[DATA_TYPE]           - 1 byte
[KEY_WIDTH]           - 2 bytes
[DATA_WIDTH]          - 2 bytes
[NUMBER_OF_RECORDS]   - 4 bytes
[HEADER_CHECKSUM]     - 4 bytes
[KEY][DATA][CHECKSUM] - Size is consistent across all records.
[KEY][DATA][CHECKSUM] - Checksum is CRC32
...
[KEY][DATA][CHECKSUM]
*/

// TODO: Implementation and error handling policy, complete documentation

/**
 * @brief Homogenous SD card database class. Best used for persistent config data.
 *
 * @warning Record ordering is not guaranteed.
 * @warning Strings are zero-padded UTF-8
 */
template <typename T>
class SDDatabase
{
    static_assert(
        std::is_same_v<T, bool> ||
            std::is_same_v<T, int32_t> ||
            std::is_same_v<T, float> ||
            std::is_same_v<T, std::string>,
        "Unsupported SDDatabase datatype");

public:
    enum class ReturnCode
    {
        OK = 0,

        // Incompatibility errors
        BAD_MAGIC_NUMBER = 1,
        VERSION_MISMATCH = 2,
        TYPE_MISMATCH = 3,

        // Possible corruption errors
        HEADER_CHECKSUM_MISMATCH = 4,
        RECORD_CHECKSUM_MISMATCH = 5,
        RECORD_COUNT_MISMATCH = 6
    };

    using MagicNumber = uint32_t;
    using VersionNumber = uint8_t;
    using KeyWidth = uint16_t;
    using DataWidth = uint16_t;
    using RecordIndex = uint32_t;

    SDDatabase(const SDDatabase &) = delete;            // non construction-copyable
    SDDatabase &operator=(const SDDatabase &) = delete; // non copyable

    /**
     * @brief Create a database class of a specific data type.
     * @param file_path Where to open/create the database file.
     * @param key_width Width in bytes of each record's key.
     * @param data_width Width in bytes of each record's data.
     *
     * @note A file's existing record widths are used if different from the given arguments.
     */
    SDDatabase(const char *file_path,
               KeyWidth key_width = 16,
               DataWidth data_width = sizeof(T));

    /**
     * @brief Initializes the database
     * 
     * Runs a file validity check and populates the variable index
     */
    ReturnCode initialize();

    /**
     * @brief Overwrites/creates a variable.
     * @throws std::out_of_range if variable_name exceeds key_width
     * @throws std::out_of_range if data exceeds data_width
     */
    void write_variable(const std::string &variable_name, const T &data);

    /**
     * @brief Retrieves a variable's data.
     * @throws std::out_of_range if variable not found.
     */
    T read_variable(const std::string &variable_name) const;

    /**
     * @brief Removes a key using swap and pop.
     * @return Returns true on success
     */
    bool remove_variable(const std::string &variable_name);

    /**
     * @brief Checks if the database contains a specific variable.
     * @return Returns true if found
     */
    bool contains(const std::string &variable_name) const;

    /**
     * @brief Returns the number of stored variables.
     * @return Number of variables
     */
    RecordIndex size() const;

private:
    inline static const MagicNumber MAGIC_NUMBER = 0xDEADC0DE;
    inline static const VersionNumber VERSION = 0;

    enum class DataType
    {
        BOOL = 0,
        INT = 1,
        FLOAT = 2,
        STRING = 3
    };

    template <typename T>
    static constexpr DataType get_data_type();

    std::string path;
    KeyWidth k_width = 0;
    DataWidth d_width = 0;

    // Populated on construction if a preexisting file is found
    std::unordered_map<std::string, RecordIndex> variables;
};

template <typename T>
SDDatabase<T>::SDDatabase(const char *file_path,
                          KeyWidth key_width,
                          DataWidth data_width) 
                          : path(file_path), 
                          k_width(key_width), 
                          d_width(data_width)
{
}

template <typename T>
typename SDDatabase<T>::ReturnCode SDDatabase<T>::initialize()
{
    fs::File file = SD.open(path, FILE_READ);

    file.readBytes()   

    return ReturnCode::OK
}