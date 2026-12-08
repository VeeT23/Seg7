#include "sddb/file/file.hpp"
#include <SD.h>

using namespace sddb;

sddb::File::File(std::string file_path, SDDBConfig &config, DataType type) : path(file_path), cfg(config)
{
    header.magic_number = Header::MAGIC_NUMBER;
    header.version = Header::VERSION;
    header.data_type = type;
    header.key_size = cfg.key_size;
    header.data_size = cfg.get_size_of_type(type);
    header.number_of_records = 0;

    identity = RecordIdentity(cfg, type);

    journal.set_identity(identity);
}

sddb::File::ReturnCode sddb::File::initialize()
{
    if (SD.exists(path.c_str()))
    {
        fs::File file = SD.open(path.c_str(), FILE_READ);

        if (!file)
        {
            return ReturnCode::FILE_OPEN_FAILED;
        }

        uint8_t header_buffer[Header::HEADER_SIZE];

        size_t bytes_read = file.readBytes(
            reinterpret_cast<char *>(header_buffer),
            sizeof(header_buffer));

        if (bytes_read != sizeof(header_buffer))
        {
            file.close();
            return ReturnCode::MALFORMED_HEADER;
        }

        Header file_header;

        try
        {
            file_header = Header::read(
                header_buffer,
                sizeof(header_buffer));
        }
        catch (const std::exception &e)
        {
            file.close();
            if (e.what() == "read_header: invalid magic number")
            {
                return ReturnCode::BAD_MAGIC_NUMBER;
            }
            if (e.what() == "read_header: unsupported version")
            {
                return ReturnCode::VERSION_MISMATCH;
            }
            if (e.what() == "read_header: invalid data type" ||
                e.what() == "read_header: invalid key width" ||
                e.what() == "read_header: invalid data width")
            {
                return ReturnCode::INVALID_HEADER;
            }
            if (e.what() == "read_header: checksum mismatch")
            {
                // TODO: Consider possible recovery by validating the rest of the file against the header.
                return ReturnCode::HEADER_CHECKSUM_MISMATCH;
            }

            return ReturnCode::MALFORMED_HEADER;
        }

        std::vector<uint8_t> journal_buffer(journal.size());

        bytes_read = file.readBytes(
            reinterpret_cast<char *>(journal_buffer.data()),
            journal_buffer.size());

        if (bytes_read != journal_buffer.size())
        {
            file.close();

            return ReturnCode::MALFORMED_JOURNAL;
        }

        Journal file_journal;

        try
        {
            file_journal = Journal::read(
                journal_buffer.data(),
                journal_buffer.size(),
                identity);
        }
        catch (const std::exception &e)
        {
            file.close();
            if (e.what() == "read_record: checksum mismatch")
            {
                return ReturnCode::MALFORMED_JOURNAL; // TODO: Corruption recovery
            }
            if (e.what() == "read_journal: invalid magic number")
            {
                return ReturnCode::BAD_JOURNAL_MAGIC_NUMBER;
            }
            if (e.what() == "read_journal: unsupported version")
            {
                return ReturnCode::JOURNAL_VERSION_MISMATCH;
            }
            if (e.what() == "read_journal: invalid write state")
            {
                return ReturnCode::INVALID_JOURNAL;
            }
            if (e.what() == "read_journal: checksum mismatch")
            {
                return ReturnCode::JOURNAL_CHECKSUM_MISMATCH;
            }

            return ReturnCode::MALFORMED_JOURNAL;
        }

        file.close();

        if (file_header.data_type != header.data_type)
        {
            return ReturnCode::TYPE_MISMATCH;
        }

        if (file_header.key_size != header.key_size)
        {
            return ReturnCode::KEY_WIDTH_MISMATCH;
        }

        if (file_header.data_size != header.data_size)
        {
            return ReturnCode::DATA_WIDTH_MISMATCH;
        }

        index_records();
        header.number_of_records = record_index.size();

        if (file_header.number_of_records != header.number_of_records)
        {
            return ReturnCode::RECORD_COUNT_MISMATCH;
        }
    }
    else
    {
        header.number_of_records = 0;

        fs::File file = SD.open(path.c_str(), FILE_WRITE);

        if (!file)
        {
            return ReturnCode::FILE_CREATION_FAILED;
        }

        uint8_t header_buffer[Header::HEADER_SIZE];

        header.write(header_buffer, Header::HEADER_SIZE);

        size_t bytes_written = file.write(header_buffer, Header::HEADER_SIZE);

        file.flush();

        std::vector<uint8_t> journal_buffer(journal.size());

        journal.write(journal_buffer.data(), journal_buffer.size());

        bytes_written += file.write(journal_buffer.data(), journal_buffer.size());

        file.close();

        if (bytes_written != Header::HEADER_SIZE + journal_buffer.size())
        {
            return ReturnCode::FILE_WRITE_FAILED;
        }
    }

    initialized = true;
    return ReturnCode::SUCCESS;
}

void sddb::File::index_records()
{
    fs::File file = SD.open(path.c_str(), FILE_READ);

    if (!file)
        return;

    if (!file.seek(Header::HEADER_SIZE))
    {
        file.close();
        return;
    }

    RecordIdentity identity = RecordIdentity(cfg, header.data_type);

    // [KEY][WIDTH][CHECKSUM]
    const size_t record_size = identity.get_size();

    if (record_size == 0)
    {
        file.close();
        return;
    }

    RecordFileIndex index = 0;

    std::vector<uint8_t> buffer(record_size);

    while (file.available() >= static_cast<int>(record_size))
    {
        size_t bytes_read = file.readBytes(
            reinterpret_cast<char *>(buffer.data()),
            record_size);

        if (bytes_read != record_size)
            break;
        try
        {
            Record record = Record::read(
                buffer.data(),
                record_size,
                identity);
            if (!record.is_empty())
                record_index.add_record(record.key, index);
        }
        catch (const std::exception &)
        {
            // TODO: Error reporting for indexing
        }

        index++;
    }

    file.close();
}

sddb::File::ReturnCode sddb::File::create_record(
    const RecordKey key)
{

    if (record_index.has_record(key))
        return ReturnCode::KEY_ALREADY_EXISTS;

    fs::File file = SD.open(path.c_str(), FILE_APPEND);

    if (!file)
        return ReturnCode::FILE_OPEN_FAILED;

    const size_t eof = file.size();
    const size_t record_size = identity.get_size();
    const size_t record_offset = Header::HEADER_SIZE + journal.size();

    if (record_size == 0 ||
        eof < record_offset ||
        (eof - record_offset) % record_size != 0)
    {
        file.close();
        return ReturnCode::FILE_WRITE_FAILED;
    }

    std::vector<uint8_t> buffer(record_size);

    Record r(key, header.data_type);
    r.write(buffer.data(), buffer.size(), identity);

    const size_t bytes_written =
        file.write(buffer.data(), buffer.size());

    file.flush();
    file.close();

    if (bytes_written != buffer.size())
        return ReturnCode::FILE_WRITE_FAILED;

    const size_t index = (eof - record_offset) / record_size;
    record_index.add_record(key, index);

    return ReturnCode::SUCCESS;
}

RecordData sddb::File::read(const RecordKey key)
{
    RecordFileIndex index = record_index.get_index(key);

    fs::File file = SD.open(path.c_str(), FILE_READ);

    if (!file)
        throw std::runtime_error("file_read: could not open file.");

    const size_t offset =
        Header::HEADER_SIZE +
        journal.size() +
        index * identity.get_size();

    if (!file.seek(offset))
    {
        file.close();
        throw std::runtime_error("file_read: could not seek file.");
    }

    std::vector<uint8_t> buffer(identity.get_size());

    size_t bytes_read = file.readBytes(
        reinterpret_cast<char *>(buffer.data()),
        buffer.size());

    file.close();

    if (bytes_read != buffer.size())
    {
        throw std::runtime_error("file_read: incomplete record.");
    }

    Record r = Record::read(buffer.data(), buffer.size(), identity);

    return r.data;
}

sddb::File::ReturnCode sddb::File::update(const RecordKey key, const RecordData data)
{

    if (!record_index.has_record(key))
        return ReturnCode::KEY_NOT_FOUND;

    fs::File file = SD.open(path.c_str(), FILE_WRITE);

    if (!file)
        return ReturnCode::FILE_OPEN_FAILED;

    const size_t record_size = identity.get_size();
    const size_t record_offset = Header::HEADER_SIZE + journal.size() + (record_index.get_index(key) * record_size);

    if (!file.seek(record_offset))
    {
        file.close();
        return ReturnCode::FILE_READ_FAILED;
    }

    Record record;

    record.key = key;
    record.data = data;

    std::vector<uint8_t> buffer(identity.get_size());

    record.write(buffer.data(), buffer.size(), identity);

    file.flush();

    size_t bytes_written = file.write(buffer.data(), buffer.size());

    file.close();

    if (bytes_written != buffer.size())
    {
        return ReturnCode::FILE_WRITE_FAILED;
    }

    return ReturnCode::SUCCESS;
}

sddb::File::ReturnCode sddb::File::delete_record(const RecordKey key)
{
    if (!record_index.has_record(key))
        return ReturnCode::KEY_NOT_FOUND;

    fs::File target_file = SD.open(path.c_str(), FILE_READ);

    if (!target_file)
        return ReturnCode::FILE_OPEN_FAILED;

    const RecordFileIndex target_record_index = record_index.get_index(key);
    const size_t record_size = identity.get_size();
    const size_t record_offset =
        Header::HEADER_SIZE + journal.size() +
        (target_record_index * record_size);

    const size_t file_size = target_file.size();

    if (record_offset + record_size > file_size)
    {
        target_file.close();
        return ReturnCode::FILE_READ_FAILED;
    }

    fs::File temp_file = SD.open("temp.bin", FILE_WRITE);

    if (!temp_file)
    {
        target_file.close();
        return ReturnCode::FILE_OPEN_FAILED;
    }

    // Copy everything before the record.
    uint8_t buffer[128];

    target_file.seek(0);

    size_t remaining = record_offset;

    while (remaining > 0)
    {
        const size_t chunk_size = min(remaining, sizeof(buffer));
        const size_t bytes_read = target_file.read(buffer, chunk_size);

        if (bytes_read != chunk_size)
        {
            target_file.close();
            temp_file.close();
            SD.remove("temp.bin");
            return ReturnCode::FILE_READ_FAILED;
        }

        if (temp_file.write(buffer, bytes_read) != bytes_read)
        {
            target_file.close();
            temp_file.close();
            SD.remove("temp.bin");
            return ReturnCode::FILE_WRITE_FAILED;
        }

        remaining -= bytes_read;
    }

    // Skip the record being deleted.
    target_file.seek(record_offset + record_size);

    // Copy everything after the deleted record.
    remaining = file_size - (record_offset + record_size);

    while (remaining > 0)
    {
        const size_t chunk_size = min(remaining, sizeof(buffer));
        const size_t bytes_read = target_file.read(buffer, chunk_size);

        if (bytes_read != chunk_size)
        {
            target_file.close();
            temp_file.close();
            SD.remove("temp.bin");
            return ReturnCode::FILE_READ_FAILED;
        }

        if (temp_file.write(buffer, bytes_read) != bytes_read)
        {
            target_file.close();
            temp_file.close();
            SD.remove("temp.bin");
            return ReturnCode::FILE_WRITE_FAILED;
        }

        remaining -= bytes_read;
    }

    target_file.close();
    temp_file.close();

    // Replace the original file.
    SD.remove(path.c_str());

    if (!SD.rename("temp.bin", path.c_str()))
        return ReturnCode::FILE_WRITE_FAILED;

    // Update the in-memory index.
    record_index.remove_record(key);

    record_index.decrement_indices_after(target_record_index);

    return ReturnCode::SUCCESS;
}

bool sddb::File::has(RecordKey key) const
{
    return record_index.has_record(key);
}

RecordFileIndex sddb::File::get_index_from_position(const size_t file_position) const
{
    const size_t record_offset = Header::HEADER_SIZE + journal.size();
    const size_t record_size = identity.get_size();

    if (file_position < record_offset)
    {
        throw std::invalid_argument(
            "get_index_from_position: position does not cover a valid record index");
    }

    if (record_size == 0)
    {
        throw std::logic_error(
            "get_index_from_position: record size cannot be zero");
    }

    return (file_position - record_offset) / record_size;
}