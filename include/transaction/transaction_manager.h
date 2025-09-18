#pragma once

#include <memory>
#include <unordered_map>
#include <mutex>
#include <vector>
#include "transaction/wal.h"
#include "common/types.h"

namespace minidb
{

    // Transaction state
    struct Transaction
    {
        TransactionId id;
        TransactionStatus status;
        LogSequenceNumber begin_lsn;
        LogSequenceNumber commit_lsn;
        uint64_t start_time;
        std::vector<LogRecord> operations;

        Transaction(TransactionId txn_id)
            : id(txn_id), status(TransactionStatus::ACTIVE),
              begin_lsn(0), commit_lsn(0), start_time(0) {}
    };

    class TransactionManager
    {
    public:
        explicit TransactionManager(std::shared_ptr<WAL> wal);
        ~TransactionManager();

        // Transaction lifecycle
        TransactionId begin_transaction();
        bool commit_transaction(TransactionId txn_id);
        bool abort_transaction(TransactionId txn_id);

        // Transaction operations
        bool log_insert(TransactionId txn_id, const Key &key, const Value &value);
        bool log_delete(TransactionId txn_id, const Key &key);

        // Recovery
        bool recover();
        void checkpoint();

        // Transaction information
        bool is_active(TransactionId txn_id) const;
        TransactionStatus get_status(TransactionId txn_id) const;
        std::vector<TransactionId> get_active_transactions() const;

        // Utility functions
        void shutdown();
        bool is_initialized() const { return initialized_; }

    private:
        std::shared_ptr<WAL> wal_;
        std::unordered_map<TransactionId, std::shared_ptr<Transaction>> transactions_;
        mutable std::mutex txn_mutex_;
        TransactionId next_txn_id_;
        bool initialized_;

        // Helper methods
        TransactionId get_next_transaction_id();
        std::shared_ptr<Transaction> get_transaction(TransactionId txn_id);
        std::shared_ptr<const Transaction> get_transaction(TransactionId txn_id) const;
        bool validate_transaction(TransactionId txn_id);
        void cleanup_transaction(TransactionId txn_id);

        // Recovery helpers
        void replay_transaction(const Transaction &txn);
        void rollback_transaction(const Transaction &txn);
    };

} // namespace minidb
