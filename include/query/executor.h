#pragma once

#include <memory>
#include <string>
#include "query/parser.h"
#include "btree/btree.h"
#include "transaction/transaction_manager.h"

namespace minidb
{

    class QueryExecutor
    {
    public:
        QueryExecutor(std::shared_ptr<BTree> btree,
                      std::shared_ptr<TransactionManager> txn_manager);
        ~QueryExecutor() = default;

        // Main execution method
        QueryResult execute_query(const std::string &query);
        QueryResult execute_ast(std::shared_ptr<ASTNode> ast);

        // Individual statement execution
        QueryResult execute_insert(std::shared_ptr<InsertNode> node);
        QueryResult execute_select(std::shared_ptr<SelectNode> node);
        QueryResult execute_get(std::shared_ptr<GetNode> node);
        QueryResult execute_delete(std::shared_ptr<DeleteNode> node);
        QueryResult execute_create_table(std::shared_ptr<ASTNode> node);
        QueryResult execute_drop_table(std::shared_ptr<ASTNode> node);

        // Transaction management
        void begin_transaction();
        void commit_transaction();
        void rollback_transaction();
        bool is_in_transaction() const;

        // Error handling
        bool has_error() const { return !last_error_.empty(); }
        const std::string &get_last_error() const { return last_error_; }
        void clear_error() { last_error_.clear(); }

    private:
        std::shared_ptr<BTree> btree_;
        std::shared_ptr<TransactionManager> txn_manager_;
        std::string last_error_;

        // Helper methods
        void set_error(const std::string &error);
        bool validate_key(const std::string &key);
        bool validate_value(const std::string &value);
        std::string sanitize_string(const std::string &str);

        // Transaction helpers
        bool ensure_transaction();
        void log_operation(const std::string &operation, const Key &key, const Value &value = "");
    };

} // namespace minidb
