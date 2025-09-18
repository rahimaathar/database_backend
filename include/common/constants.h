#pragma once

#include <cstdint>

namespace minidb
{

    // Page and buffer constants
    constexpr uint64_t PAGE_SIZE = 4096;        // 4KB pages
    constexpr uint64_t BUFFER_POOL_SIZE = 1000; // Number of pages in buffer pool

    // B+ Tree constants
    constexpr uint64_t MAX_KEYS_PER_NODE = 100;
    constexpr uint64_t MIN_KEYS_PER_NODE = MAX_KEYS_PER_NODE / 2;

    // File paths
    constexpr const char *DATA_FILE = "data/database.db";
    constexpr const char *WAL_FILE = "logs/wal.log";
    constexpr const char *METADATA_FILE = "data/metadata.db";

    // HTTP server constants
    constexpr uint16_t DEFAULT_PORT = 8080;
    constexpr const char *DEFAULT_HOST = "0.0.0.0";

    // Transaction constants
    constexpr uint64_t MAX_TRANSACTION_ID = 0xFFFFFFFFFFFFFFFF;
    constexpr uint64_t INITIAL_LSN = 1;

    // Timeout constants (in milliseconds)
    constexpr uint64_t LOCK_TIMEOUT = 5000;
    constexpr uint64_t WAL_FLUSH_TIMEOUT = 1000;

    // Error messages
    namespace errors
    {
        constexpr const char *KEY_NOT_FOUND = "Key not found";
        constexpr const char *DUPLICATE_KEY = "Duplicate key";
        constexpr const char *INVALID_QUERY = "Invalid query syntax";
        constexpr const char *TRANSACTION_ABORTED = "Transaction aborted";
        constexpr const char *DISK_FULL = "Disk full";
        constexpr const char *CORRUPTED_DATA = "Data corruption detected";
        constexpr const char *LOCK_TIMEOUT = "Lock timeout";
    }

    // Success messages
    namespace messages
    {
        constexpr const char *INSERT_SUCCESS = "Insert successful";
        constexpr const char *DELETE_SUCCESS = "Delete successful";
        constexpr const char *TRANSACTION_COMMITTED = "Transaction committed";
        constexpr const char *QUERY_EXECUTED = "Query executed successfully";
    }

} // namespace minidb
