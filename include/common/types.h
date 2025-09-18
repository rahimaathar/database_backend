#pragma once

#include <cstdint>
#include <string>
#include <vector>
#include <memory>
#include <optional>

namespace minidb
{

    // Basic types
    using Key = std::string;
    using Value = std::string;
    using PageId = uint64_t;
    using TransactionId = uint64_t;
    using LogSequenceNumber = uint64_t;

    // Key-value pair
    struct KeyValuePair
    {
        Key key;
        Value value;

        KeyValuePair() = default;
        KeyValuePair(const Key &k, const Value &v) : key(k), value(v) {}

        bool operator<(const KeyValuePair &other) const
        {
            return key < other.key;
        }

        bool operator==(const KeyValuePair &other) const
        {
            return key == other.key && value == other.value;
        }
    };

    // B+ Tree node types
    enum class NodeType : uint8_t
    {
        LEAF = 0,
        INTERNAL = 1
    };

    // Query types
    enum class QueryType : uint8_t
    {
        INSERT = 0,
        GET = 1,
        SELECT = 2,
        DELETE = 3,
        CREATE_TABLE = 4,
        DROP_TABLE = 5
    };

    // Query result
    struct QueryResult
    {
        bool success;
        std::string message;
        std::vector<KeyValuePair> data;
        uint64_t rows_affected;

        QueryResult() : success(false), rows_affected(0) {}
        QueryResult(bool s, const std::string &msg) : success(s), message(msg), rows_affected(0) {}
    };

    // Transaction status
    enum class TransactionStatus : uint8_t
    {
        ACTIVE = 0,
        COMMITTED = 1,
        ABORTED = 2
    };

    // WAL record types
    enum class LogRecordType : uint8_t
    {
        BEGIN = 0,
        COMMIT = 1,
        ABORT = 2,
        INSERT = 3,
        DELETE = 4,
        CHECKPOINT = 5
    };

    // WAL record structure
    struct LogRecord
    {
        LogSequenceNumber lsn;
        TransactionId txn_id;
        LogRecordType type;
        std::string data;
        uint64_t timestamp;

        LogRecord() : lsn(0), txn_id(0), type(LogRecordType::BEGIN), timestamp(0) {}
    };

    // B+ Tree node structure for visualization
    struct TreeNode
    {
        NodeType type;
        std::vector<Key> keys;
        std::vector<Value> values;                       // Only for leaf nodes
        std::vector<std::shared_ptr<TreeNode>> children; // Only for internal nodes
        bool is_leaf;
        int level;

        TreeNode() : type(NodeType::LEAF), is_leaf(true), level(0) {}
    };

    // API response structures
    struct InsertRequest
    {
        Key key;
        Value value;
    };

    struct InsertResponse
    {
        bool success;
        std::string message;
        uint64_t rows_affected;
    };

    struct GetResponse
    {
        bool success;
        std::string message;
        std::optional<Value> value;
    };

    struct QueryRequest
    {
        std::string query;
    };

    struct TreeResponse
    {
        bool success;
        std::string message;
        std::shared_ptr<TreeNode> root;
        int depth;
        int node_count;
    };

} // namespace minidb
