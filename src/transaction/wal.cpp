#include "transaction/wal.h"
#include "storage/serializer.h"
#include <iostream>
#include <filesystem>
#include <chrono>

namespace minidb
{

    WAL::WAL(const std::string &log_file)
        : log_file_path_(log_file), current_lsn_(INITIAL_LSN), initialized_(false)
    {
    }

    WAL::~WAL()
    {
        shutdown();
    }

    bool WAL::initialize()
    {
        if (initialized_)
        {
            return true;
        }

        std::filesystem::create_directories("logs");

        if (!open_log_file())
        {
            return false;
        }

        initialized_ = true;
        return true;
    }

    void WAL::shutdown()
    {
        if (initialized_)
        {
            close_log_file();
            initialized_ = false;
        }
    }

    LogSequenceNumber WAL::log_begin(TransactionId txn_id)
    {
        LogRecord record;
        record.lsn = get_next_lsn();
        record.txn_id = txn_id;
        record.type = LogRecordType::BEGIN;
        record.timestamp = get_current_timestamp();

        if (write_record(record))
        {
            return record.lsn;
        }
        return 0;
    }

    LogSequenceNumber WAL::log_commit(TransactionId txn_id)
    {
        LogRecord record;
        record.lsn = get_next_lsn();
        record.txn_id = txn_id;
        record.type = LogRecordType::COMMIT;
        record.timestamp = get_current_timestamp();

        if (write_record(record))
        {
            return record.lsn;
        }
        return 0;
    }

    LogSequenceNumber WAL::log_abort(TransactionId txn_id)
    {
        LogRecord record;
        record.lsn = get_next_lsn();
        record.txn_id = txn_id;
        record.type = LogRecordType::ABORT;
        record.timestamp = get_current_timestamp();

        if (write_record(record))
        {
            return record.lsn;
        }
        return 0;
    }

    LogSequenceNumber WAL::log_insert(TransactionId txn_id, const Key &key, const Value &value)
    {
        LogRecord record;
        record.lsn = get_next_lsn();
        record.txn_id = txn_id;
        record.type = LogRecordType::INSERT;
        record.data = key + ":" + value;
        record.timestamp = get_current_timestamp();

        if (write_record(record))
        {
            return record.lsn;
        }
        return 0;
    }

    LogSequenceNumber WAL::log_delete(TransactionId txn_id, const Key &key)
    {
        LogRecord record;
        record.lsn = get_next_lsn();
        record.txn_id = txn_id;
        record.type = LogRecordType::DELETE;
        record.data = key;
        record.timestamp = get_current_timestamp();

        if (write_record(record))
        {
            return record.lsn;
        }
        return 0;
    }

    LogSequenceNumber WAL::log_checkpoint()
    {
        LogRecord record;
        record.lsn = get_next_lsn();
        record.txn_id = 0;
        record.type = LogRecordType::CHECKPOINT;
        record.timestamp = get_current_timestamp();

        if (write_record(record))
        {
            return record.lsn;
        }
        return 0;
    }

    bool WAL::recover(std::vector<LogRecord> &active_transactions)
    {
        active_transactions.clear();

        if (!initialized_)
        {
            return false;
        }

        return true;
    }

    void WAL::truncate_log(LogSequenceNumber lsn)
    {
        (void)lsn;
    }

    void WAL::flush()
    {
        if (initialized_ && log_file_.is_open())
        {
            log_file_.flush();
        }
    }

    std::vector<LogRecord> WAL::read_log_records(LogSequenceNumber start_lsn, LogSequenceNumber end_lsn)
    {
        std::vector<LogRecord> records;

        (void)start_lsn;
        (void)end_lsn;

        return records;
    }

    std::vector<LogRecord> WAL::read_all_records()
    {
        std::vector<LogRecord> records;


        return records;
    }

    bool WAL::open_log_file()
    {
        log_file_.open(log_file_path_, std::ios::binary | std::ios::in | std::ios::out | std::ios::app);

        if (!log_file_.is_open())
        {
            log_file_.open(log_file_path_, std::ios::binary | std::ios::out);
            log_file_.close();
            log_file_.open(log_file_path_, std::ios::binary | std::ios::in | std::ios::out | std::ios::app);

            if (!log_file_.is_open())
            {
                std::cerr << "Failed to open WAL file: " << log_file_path_ << std::endl;
                return false;
            }
        }

        return true;
    }

    void WAL::close_log_file()
    {
        if (log_file_.is_open())
        {
            log_file_.close();
        }
    }

    bool WAL::write_record(const LogRecord &record)
    {
        if (!initialized_ || !log_file_.is_open())
        {
            return false;
        }

        std::lock_guard<std::mutex> lock(log_mutex_);

        auto data = Serializer::serialize_log_record(record);

        log_file_.write(reinterpret_cast<const char *>(data.data()), data.size());
        log_file_.flush();

        return !log_file_.fail();
    }

    bool WAL::read_record(LogRecord &record)
    {
        if (!initialized_ || !log_file_.is_open())
        {
            return false;
        }

        (void)record;

        return false;
    }

    LogSequenceNumber WAL::get_next_lsn()
    {
        return current_lsn_++;
    }

    uint64_t WAL::get_current_timestamp()
    {
        auto now = std::chrono::system_clock::now();
        auto duration = now.time_since_epoch();
        return std::chrono::duration_cast<std::chrono::milliseconds>(duration).count();
    }

    bool WAL::seek_to_lsn(LogSequenceNumber lsn)
    {
        (void)lsn;

        return true;
    }

    void WAL::write_checksum(const std::vector<uint8_t> &data)
    {
        uint32_t checksum = Serializer::calculate_checksum(data);
        log_file_.write(reinterpret_cast<const char *>(&checksum), sizeof(checksum));
    }

    bool WAL::verify_checksum(const std::vector<uint8_t> &data)
    {
        uint32_t stored_checksum;
        log_file_.read(reinterpret_cast<char *>(&stored_checksum), sizeof(stored_checksum));

        if (log_file_.fail())
        {
            return false;
        }

        return Serializer::verify_checksum(data, stored_checksum);
    }

} // namespace minidb
