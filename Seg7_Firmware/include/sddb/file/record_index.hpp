#include <vector>
#include "record.hpp"
#include "header.hpp"

namespace sddb
{
    class RecordIndex
    {
    public:
        void add_record(const RecordKey key, RecordFileIndex index_in_file);
        bool remove_record(const RecordKey key);
        void decrement_indices_after(const RecordFileIndex index);

        bool has_record(const RecordKey key) const;
        RecordFileIndex get_index(const RecordKey key) const;

        size_t size() const;

    private:
        std::vector<RecordKey> keys;
        std::vector<RecordFileIndex> indices;
    };
} // namespace sddb
