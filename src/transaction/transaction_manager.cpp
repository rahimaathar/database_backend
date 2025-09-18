#include "transaction/transaction_manager.h"
#include "transaction/wal.h"

namespace minidb
{

    TransactionManager::TransactionManager(std::shared_ptr<WAL> wal)
        : wal_(wal), next_txn_id_(1), initialized_(false)
    {
        if (wal_ && wal_->is_initialized())
        {
            initialized_ = true;
        }
    }

    TransactionManager::~TransactionManager()
    {
        shutdown();
    }

    TransactionId TransactionManager::begin_transaction()
    {
        if (!initialized_)
        {
            return 0;
        }

        TransactionId txn_id = get_next_transaction_id();

        auto transaction = std::make_shared<Transaction>(txn_id);
        transaction->begin_lsn = wal_->log_begin(txn_id);
        transaction->start_time = std::chrono::duration_cast<std::chrono::milliseconds>(
                                      std::chrono::system_clock::now().time_since_epoch())
                                      .count();

        std::lock_guard<std::mutex> lock(txn_mutex_);
        transactions_[txn_id] = transaction;

        return txn_id;
    }

    bool TransactionManager::commit_transaction(TransactionId txn_id)
    {
        if (!initialized_)
        {
            return false;
        }

        std::lock_guard<std::mutex> lock(txn_mutex_);

        auto transaction = get_transaction(txn_id);
        if (!transaction)
        {
            return false;
        }

        if (transaction->status != TransactionStatus::ACTIVE)
        {
            return false;
        }

        transaction->commit_lsn = wal_->log_commit(txn_id);
        transaction->status = TransactionStatus::COMMITTED;

        cleanup_transaction(txn_id);

        return true;
    }

    bool TransactionManager::abort_transaction(TransactionId txn_id)
    {
        if (!initialized_)
        {
            return false;
        }

        std::lock_guard<std::mutex> lock(txn_mutex_);

        auto transaction = get_transaction(txn_id);
        if (!transaction)
        {
            return false;
        }

        if (transaction->status != TransactionStatus::ACTIVE)
        {
            return false;
        }

        wal_->log_abort(txn_id);
        transaction->status = TransactionStatus::ABORTED;

        cleanup_transaction(txn_id);

        return true;
    }

    bool TransactionManager::log_insert(TransactionId txn_id, const Key &key, const Value &value)
    {
        if (!initialized_ || !wal_)
        {
            return false;
        }

        std::lock_guard<std::mutex> lock(txn_mutex_);

        auto transaction = get_transaction(txn_id);
        if (!transaction || transaction->status != TransactionStatus::ACTIVE)
        {
            return false;
        }

        LogRecord record;
        record.lsn = wal_->log_insert(txn_id, key, value);
        record.txn_id = txn_id;
        record.type = LogRecordType::INSERT;
        record.data = key + ":" + value;

        transaction->operations.push_back(record);

        return true;
    }

    bool TransactionManager::log_delete(TransactionId txn_id, const Key &key)
    {
        if (!initialized_ || !wal_)
        {
            return false;
        }

        std::lock_guard<std::mutex> lock(txn_mutex_);

        auto transaction = get_transaction(txn_id);
        if (!transaction || transaction->status != TransactionStatus::ACTIVE)
        {
            return false;
        }

        LogRecord record;
        record.lsn = wal_->log_delete(txn_id, key);
        record.txn_id = txn_id;
        record.type = LogRecordType::DELETE;
        record.data = key;

        transaction->operations.push_back(record);

        return true;
    }

    bool TransactionManager::recover()
    {
        if (!initialized_ || !wal_)
        {
            return false;
        }

        std::vector<LogRecord> active_transactions;
        if (!wal_->recover(active_transactions))
        {
            return false;
        }


        return true;
    }

    void TransactionManager::checkpoint()
    {
        if (!initialized_ || !wal_)
        {
            return;
        }

        wal_->log_checkpoint();
        wal_->flush();
    }

    bool TransactionManager::is_active(TransactionId txn_id) const
    {
        std::lock_guard<std::mutex> lock(txn_mutex_);

        auto transaction = get_transaction(txn_id);
        return transaction && transaction->status == TransactionStatus::ACTIVE;
    }

    TransactionStatus TransactionManager::get_status(TransactionId txn_id) const
    {
        std::lock_guard<std::mutex> lock(txn_mutex_);

        auto transaction = get_transaction(txn_id);
        if (!transaction)
        {
            return TransactionStatus::ABORTED;
        }

        return transaction->status;
    }

    std::vector<TransactionId> TransactionManager::get_active_transactions() const
    {
        std::lock_guard<std::mutex> lock(txn_mutex_);

        std::vector<TransactionId> active_txns;
        for (const auto &pair : transactions_)
        {
            if (pair.second->status == TransactionStatus::ACTIVE)
            {
                active_txns.push_back(pair.first);
            }
        }

        return active_txns;
    }

    void TransactionManager::shutdown()
    {
        if (initialized_)
        {
            auto active_txns = get_active_transactions();
            for (TransactionId txn_id : active_txns)
            {
                abort_transaction(txn_id);
            }

            initialized_ = false;
        }
    }

    TransactionId TransactionManager::get_next_transaction_id()
    {
        return next_txn_id_++;
    }

    std::shared_ptr<Transaction> TransactionManager::get_transaction(TransactionId txn_id)
    {
        auto it = transactions_.find(txn_id);
        if (it != transactions_.end())
        {
            return it->second;
        }
        return nullptr;
    }

    std::shared_ptr<const Transaction> TransactionManager::get_transaction(TransactionId txn_id) const
    {
        auto it = transactions_.find(txn_id);
        if (it != transactions_.end())
        {
            return it->second;
        }
        return nullptr;
    }

    bool TransactionManager::validate_transaction(TransactionId txn_id)
    {
        auto transaction = get_transaction(txn_id);
        return transaction && transaction->status == TransactionStatus::ACTIVE;
    }

    void TransactionManager::cleanup_transaction(TransactionId txn_id)
    {
        transactions_.erase(txn_id);
    }

    void TransactionManager::replay_transaction(const Transaction &txn)
    {
        (void)txn;
    }

    void TransactionManager::rollback_transaction(const Transaction &txn)
    {
        (void)txn;
    }

} // namespace minidb
