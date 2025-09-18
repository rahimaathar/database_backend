#pragma once

#include <string>
#include <vector>
#include <fstream>
#include <mutex>
#include <memory>
#include "common/types.h"
#include "common/constants.h"

namespace minidb
{

    class WAL
    {
    public:
        explicit WAL(const std::string &log_file = WAL_FILE);
        ~WAL();

        // Initialization and cleanup
        bool initialize();
        void shutdown();

        // Logging operations
        LogSequenceNumber log_begin(TransactionId txn_id);
        LogSequenceNumber log_commit(TransactionId txn_id);
        LogSequenceNumber log_abort(TransactionId txn_id);
        LogSequenceNumber log_insert(TransactionId txn_id, const Key &key, const Value &value);
        LogSequenceNumber log_delete(TransactionId txn_id, const Key &key);
        LogSequenceNumber log_checkpoint();

        // Recovery operations
        bool recover(std::vector<LogRecord> &active_transactions);
        void truncate_log(LogSequenceNumber lsn);

        // Utility functions
        void flush();
        uint64_t get_current_lsn() const { return current_lsn_; }
        bool is_initialized() const { return initialized_; }

        // Log analysis
        std::vector<LogRecord> read_log_records(LogSequenceNumber start_lsn, LogSequenceNumber end_lsn);
        std::vector<LogRecord> read_all_records();

    private:
        std::string log_file_path_;
        std::fstream log_file_;
        std::mutex log_mutex_;
        LogSequenceNumber current_lsn_;
        bool initialized_;

        // File operations
        bool open_log_file();
        void close_log_file();
        bool write_record(const LogRecord &record);
        bool read_record(LogRecord &record);

        // Helper methods
        LogSequenceNumber get_next_lsn();
        uint64_t get_current_timestamp();
        bool seek_to_lsn(LogSequenceNumber lsn);
        void write_checksum(const std::vector<uint8_t> &data);
        bool verify_checksum(const std::vector<uint8_t> &data);
    };

} // namespace minidb
