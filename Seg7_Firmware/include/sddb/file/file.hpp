#pragma once

#include <string>

#include "schema.hpp"
#include "header.hpp"
#include "journal.hpp"
#include "record_index.hpp"

namespace sddb
{
    /**
     * The database is organized into files with each file storing a single datatype.
     * Files consist of a header, a journal, and the data records.
     */
    class File
    {
    public:
        enum class ReturnCode
        {
            SUCCESS,

            // Incompatibility errors
            BAD_MAGIC_NUMBER,
            BAD_JOURNAL_MAGIC_NUMBER,
            VERSION_MISMATCH,
            JOURNAL_VERSION_MISMATCH,
            TYPE_MISMATCH,
            INVALID_HEADER,
            INVALID_JOURNAL,

            KEY_WIDTH_MISMATCH,
            DATA_WIDTH_MISMATCH,

            // File Errors

            FILE_OPEN_FAILED,
            FILE_CREATION_FAILED,
            FILE_READ_FAILED,
            FILE_WRITE_FAILED,

            // Corruption errors
            MALFORMED_HEADER,
            HEADER_CHECKSUM_MISMATCH,
            RECORD_CHECKSUM_MISMATCH,
            RECORD_COUNT_MISMATCH,

            MALFORMED_JOURNAL,
            JOURNAL_CHECKSUM_MISMATCH,

            KEY_NOT_FOUND,
            KEY_ALREADY_EXISTS
        };

        File(std::string file_path, SDDBConfig& config, DataType type);

        ReturnCode initialize();

        bool has(RecordKey key) const;

        ReturnCode create_record(const RecordKey key);
        RecordData read(const RecordKey key);
        ReturnCode update(const RecordKey key, const  RecordData data); 
        ReturnCode delete_record(const RecordKey key);

    private:

        RecordFileIndex get_index_from_position(const size_t file_position) const;

        void index_records();

        std::string path;
        Header header;
        Journal journal;
        RecordIndex record_index;
        SDDBConfig& cfg;
        RecordIdentity identity;

        bool initialized = false;
    };
} // namespace sddb

