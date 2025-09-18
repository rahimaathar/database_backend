#include "storage/serializer.h"
#include <cstring>

namespace minidb
{

    std::vector<uint8_t> Serializer::serialize_key_value(const KeyValuePair &kv)
    {
        std::vector<uint8_t> result;

        auto key_data = serialize_string(kv.key);
        result.insert(result.end(), key_data.begin(), key_data.end());

        auto value_data = serialize_string(kv.value);
        result.insert(result.end(), value_data.begin(), value_data.end());

        return result;
    }

    bool Serializer::deserialize_key_value(const std::vector<uint8_t> &data, KeyValuePair &kv)
    {
        size_t offset = 0;

        if (!deserialize_string(data, offset, kv.key))
        {
            return false;
        }

        if (!deserialize_string(data, offset, kv.value))
        {
            return false;
        }

        return true;
    }

    std::vector<uint8_t> Serializer::serialize_string(const std::string &str)
    {
        std::vector<uint8_t> result;

        auto length_data = serialize_uint32(static_cast<uint32_t>(str.length()));
        result.insert(result.end(), length_data.begin(), length_data.end());

        result.insert(result.end(), str.begin(), str.end());

        return result;
    }

    bool Serializer::deserialize_string(const std::vector<uint8_t> &data, size_t &offset, std::string &str)
    {
        uint32_t length;
        if (!deserialize_uint32(data, offset, length))
        {
            return false;
        }

        if (offset + length > data.size())
        {
            return false;
        }

        str.assign(reinterpret_cast<const char *>(&data[offset]), length);
        offset += length;

        return true;
    }

    std::vector<uint8_t> Serializer::serialize_uint64(uint64_t value)
    {
        std::vector<uint8_t> result(8);
        std::memcpy(result.data(), &value, 8);
        return result;
    }

    bool Serializer::deserialize_uint64(const std::vector<uint8_t> &data, size_t &offset, uint64_t &value)
    {
        if (offset + 8 > data.size())
        {
            return false;
        }

        std::memcpy(&value, &data[offset], 8);
        offset += 8;

        return true;
    }

    std::vector<uint8_t> Serializer::serialize_uint32(uint32_t value)
    {
        std::vector<uint8_t> result(4);
        std::memcpy(result.data(), &value, 4);
        return result;
    }

    bool Serializer::deserialize_uint32(const std::vector<uint8_t> &data, size_t &offset, uint32_t &value)
    {
        if (offset + 4 > data.size())
        {
            return false;
        }

        std::memcpy(&value, &data[offset], 4);
        offset += 4;

        return true;
    }

    std::vector<uint8_t> Serializer::serialize_uint8(uint8_t value)
    {
        return {value};
    }

    bool Serializer::deserialize_uint8(const std::vector<uint8_t> &data, size_t &offset, uint8_t &value)
    {
        if (offset >= data.size())
        {
            return false;
        }

        value = data[offset++];
        return true;
    }

    std::vector<uint8_t> Serializer::serialize_log_record(const LogRecord &record)
    {
        std::vector<uint8_t> result;

        auto lsn_data = serialize_uint64(record.lsn);
        result.insert(result.end(), lsn_data.begin(), lsn_data.end());

        auto txn_data = serialize_uint64(record.txn_id);
        result.insert(result.end(), txn_data.begin(), txn_data.end());

        auto type_data = serialize_uint8(static_cast<uint8_t>(record.type));
        result.insert(result.end(), type_data.begin(), type_data.end());

        auto data_data = serialize_string(record.data);
        result.insert(result.end(), data_data.begin(), data_data.end());

        auto timestamp_data = serialize_uint64(record.timestamp);
        result.insert(result.end(), timestamp_data.begin(), timestamp_data.end());

        return result;
    }

    bool Serializer::deserialize_log_record(const std::vector<uint8_t> &data, LogRecord &record)
    {
        size_t offset = 0;

        if (!deserialize_uint64(data, offset, record.lsn))
        {
            return false;
        }

        if (!deserialize_uint64(data, offset, record.txn_id))
        {
            return false;
        }

        uint8_t type_raw;
        if (!deserialize_uint8(data, offset, type_raw))
        {
            return false;
        }
        record.type = static_cast<LogRecordType>(type_raw);

        if (!deserialize_string(data, offset, record.data))
        {
            return false;
        }

        if (!deserialize_uint64(data, offset, record.timestamp))
        {
            return false;
        }

        return true;
    }

    uint32_t Serializer::calculate_checksum(const std::vector<uint8_t> &data)
    {
        uint32_t checksum = 0;
        for (uint8_t byte : data)
        {
            checksum = (checksum << 1) + byte;
        }
        return checksum;
    }

    bool Serializer::verify_checksum(const std::vector<uint8_t> &data, uint32_t checksum)
    {
        return calculate_checksum(data) == checksum;
    }

} // namespace minidb
