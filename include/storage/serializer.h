#pragma once

#include <string>
#include <vector>
#include <cstdint>
#include "common/types.h"

namespace minidb
{

    class Serializer
    {
    public:
        // Serialization methods
        static std::vector<uint8_t> serialize_key_value(const KeyValuePair &kv);
        static bool deserialize_key_value(const std::vector<uint8_t> &data, KeyValuePair &kv);

        static std::vector<uint8_t> serialize_string(const std::string &str);
        static bool deserialize_string(const std::vector<uint8_t> &data, size_t &offset, std::string &str);

        static std::vector<uint8_t> serialize_uint64(uint64_t value);
        static bool deserialize_uint64(const std::vector<uint8_t> &data, size_t &offset, uint64_t &value);

        static std::vector<uint8_t> serialize_uint32(uint32_t value);
        static bool deserialize_uint32(const std::vector<uint8_t> &data, size_t &offset, uint32_t &value);

        static std::vector<uint8_t> serialize_uint8(uint8_t value);
        static bool deserialize_uint8(const std::vector<uint8_t> &data, size_t &offset, uint8_t &value);

        // Vector serialization
        template <typename T>
        static std::vector<uint8_t> serialize_vector(const std::vector<T> &vec,
                                                     std::vector<uint8_t> (*serialize_func)(const T &));

        template <typename T>
        static bool deserialize_vector(const std::vector<uint8_t> &data, size_t &offset,
                                       std::vector<T> &vec,
                                       bool (*deserialize_func)(const std::vector<uint8_t> &, size_t &, T &));

        // Log record serialization
        static std::vector<uint8_t> serialize_log_record(const LogRecord &record);
        static bool deserialize_log_record(const std::vector<uint8_t> &data, LogRecord &record);

        // Utility functions
        static uint32_t calculate_checksum(const std::vector<uint8_t> &data);
        static bool verify_checksum(const std::vector<uint8_t> &data, uint32_t checksum);

    private:
        static constexpr uint32_t MAGIC_NUMBER = 0x4D494E49; // "MINI"
        static constexpr uint32_t VERSION = 1;
    };

    // Template implementations
    template <typename T>
    std::vector<uint8_t> Serializer::serialize_vector(const std::vector<T> &vec,
                                                      std::vector<uint8_t> (*serialize_func)(const T &))
    {
        auto size_data = serialize_uint32(static_cast<uint32_t>(vec.size()));
        std::vector<uint8_t> result = size_data;

        for (const auto &item : vec)
        {
            auto item_data = serialize_func(item);
            result.insert(result.end(), item_data.begin(), item_data.end());
        }

        return result;
    }

    template <typename T>
    bool Serializer::deserialize_vector(const std::vector<uint8_t> &data, size_t &offset,
                                        std::vector<T> &vec,
                                        bool (*deserialize_func)(const std::vector<uint8_t> &, size_t &, T &))
    {
        uint32_t size;
        if (!deserialize_uint32(data, offset, size))
        {
            return false;
        }

        vec.clear();
        vec.reserve(size);

        for (uint32_t i = 0; i < size; ++i)
        {
            T item;
            if (!deserialize_func(data, offset, item))
            {
                return false;
            }
            vec.push_back(item);
        }

        return true;
    }

} // namespace minidb
