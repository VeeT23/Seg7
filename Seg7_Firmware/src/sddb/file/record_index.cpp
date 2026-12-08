#include "sddb/file/record_index.hpp"

#include <algorithm>
#include <stdexcept>

using namespace sddb;

void RecordIndex::add_record(const RecordKey key, RecordFileIndex index_in_file)
{
    // Find the insertion position using binary search.
    auto it = std::lower_bound(keys.begin(), keys.end(), key);

    auto pos = std::distance(keys.begin(), it);

    // If the key already exists, update its file index.
    if (it != keys.end() && *it == key)
    {
        indices[pos] = index_in_file;
        return;
    }

    // Insert both values at the same position.
    keys.insert(it, key);
    indices.insert(indices.begin() + pos, index_in_file);
}

bool RecordIndex::remove_record(const RecordKey key)
{
    auto it = std::lower_bound(keys.begin(), keys.end(), key);

    if (it == keys.end() || *it != key)
        return false;

    auto pos = std::distance(keys.begin(), it);

    keys.erase(it);
    indices.erase(indices.begin() + pos);

    return true;
}

void RecordIndex::decrement_indices_after(const RecordFileIndex index)
{
    for (RecordFileIndex& idx : indices)
    {
        if (idx > index)
        {
            idx--;
        }
    }
}

bool RecordIndex::has_record(const RecordKey key) const
{
    auto it = std::lower_bound(keys.begin(), keys.end(), key);

    return it != keys.end() && *it == key;
}

RecordFileIndex RecordIndex::get_index(const RecordKey key) const
{
    auto it = std::lower_bound(keys.begin(), keys.end(), key);

    if (it == keys.end() || *it != key)
        throw std::out_of_range("Record key not found");

    auto pos = std::distance(keys.begin(), it);

    return indices[pos];
}

size_t RecordIndex::size() const
{
    return keys.size();
}