#include "query/executor.h"
#include "query/parser.h"
#include "btree/btree.h"
#include "transaction/transaction_manager.h"
#include <iostream>

namespace minidb
{

    QueryExecutor::QueryExecutor(std::shared_ptr<BTree> btree, std::shared_ptr<TransactionManager> txn_manager)
        : btree_(btree), txn_manager_(txn_manager)
    {
    }

    QueryResult QueryExecutor::execute_query(const std::string &query)
    {
        QueryResult result;
        result.success = false;
        result.message = "";
        result.data.clear();
        result.rows_affected = 0;

        try
        {
            SQLParser parser(query);
            auto ast = parser.parse();

            if (parser.has_error())
            {
                result.message = "Parse error: " + parser.get_error();
                return result;
            }

            if (!ast)
            {
                result.message = "Failed to parse query";
                return result;
            }

            return execute_ast(ast);
        }
        catch (const std::exception &e)
        {
            result.message = "Execution error: " + std::string(e.what());
            return result;
        }
    }

    QueryResult QueryExecutor::execute_ast(std::shared_ptr<ASTNode> ast)
    {
        QueryResult result;
        result.success = false;
        result.message = "";
        result.data.clear();
        result.rows_affected = 0;

        if (!ast)
        {
            result.message = "Invalid AST";
            return result;
        }

        switch (ast->get_type())
        {
        case ASTNodeType::INSERT:
            return execute_insert(std::static_pointer_cast<InsertNode>(ast));
        case ASTNodeType::SELECT:
            return execute_select(std::static_pointer_cast<SelectNode>(ast));
        case ASTNodeType::GET:
            return execute_get(std::static_pointer_cast<GetNode>(ast));
        case ASTNodeType::DELETE:
            return execute_delete(std::static_pointer_cast<DeleteNode>(ast));
        default:
            result.message = "Unsupported operation: " + ast->to_string();
            return result;
        }
    }

    QueryResult QueryExecutor::execute_insert(std::shared_ptr<InsertNode> insert_node)
    {
        QueryResult result;
        result.success = false;
        result.message = "";
        result.data.clear();
        result.rows_affected = 0;

        if (!btree_)
        {
            result.message = "B+ Tree not initialized";
            return result;
        }

        TransactionId txn_id = 0;
        if (txn_manager_)
        {
            txn_id = txn_manager_->begin_transaction();
        }

        try
        {
            bool success = btree_->insert(insert_node->get_key(), insert_node->get_value());

            if (success)
            {
                if (txn_manager_)
                {
                    txn_manager_->commit_transaction(txn_id);
                }

                result.success = true;
                result.message = "Data inserted successfully";
                result.rows_affected = 1;

                KeyValuePair kvp;
                kvp.key = insert_node->get_key();
                kvp.value = insert_node->get_value();
                result.data.push_back(kvp);
            }
            else
            {
                if (txn_manager_)
                {
                    txn_manager_->abort_transaction(txn_id);
                }

                result.message = "Failed to insert data";
            }
        }
        catch (const std::exception &e)
        {
            if (txn_manager_)
            {
                txn_manager_->abort_transaction(txn_id);
            }

            result.message = "Insert error: " + std::string(e.what());
        }

        return result;
    }

    QueryResult QueryExecutor::execute_select(std::shared_ptr<SelectNode> select_node)
    {
        QueryResult result;
        result.success = false;
        result.message = "";
        result.data.clear();
        result.rows_affected = 0;

        if (!btree_)
        {
            result.message = "B+ Tree not initialized";
            return result;
        }

        try
        {
            if (select_node->is_range_query())
            {
                auto all_data = btree_->get_all();

                result.success = true;
                result.message = "Query executed successfully";
                result.data = all_data;
                result.rows_affected = static_cast<int>(all_data.size());
            }
            else
            {
                auto value = btree_->get(select_node->get_key());

                if (value)
                {
                    result.success = true;
                    result.message = "Value retrieved successfully";

                    KeyValuePair kvp;
                    kvp.key = select_node->get_key();
                    kvp.value = *value;
                    result.data.push_back(kvp);
                    result.rows_affected = 1;
                }
                else
                {
                    result.success = true;
                    result.message = "Key not found";
                    result.rows_affected = 0;
                }
            }
        }
        catch (const std::exception &e)
        {
            result.message = "Select error: " + std::string(e.what());
        }

        return result;
    }

    QueryResult QueryExecutor::execute_get(std::shared_ptr<GetNode> get_node)
    {
        QueryResult result;
        result.success = false;
        result.message = "";
        result.data.clear();
        result.rows_affected = 0;

        if (!btree_)
        {
            result.message = "B+ Tree not initialized";
            return result;
        }

        try
        {
            auto value = btree_->get(get_node->get_key());

            if (value)
            {
                result.success = true;
                result.message = "Value retrieved successfully";

                KeyValuePair kvp;
                kvp.key = get_node->get_key();
                kvp.value = *value;
                result.data.push_back(kvp);
                result.rows_affected = 1;
            }
            else
            {
                result.success = true;
                result.message = "Key not found";
                result.rows_affected = 0;
            }
        }
        catch (const std::exception &e)
        {
            result.message = "Get error: " + std::string(e.what());
        }

        return result;
    }

    QueryResult QueryExecutor::execute_delete(std::shared_ptr<DeleteNode> delete_node)
    {
        QueryResult result;
        result.success = false;
        result.message = "";
        result.data.clear();
        result.rows_affected = 0;

        if (!btree_)
        {
            result.message = "B+ Tree not initialized";
            return result;
        }

        TransactionId txn_id = 0;
        if (txn_manager_)
        {
            txn_id = txn_manager_->begin_transaction();
        }

        try
        {
            auto value = btree_->get(delete_node->get_key());

            bool success = btree_->remove(delete_node->get_key());

            if (success)
            {
                if (txn_manager_)
                {
                    txn_manager_->commit_transaction(txn_id);
                }

                result.success = true;
                result.message = "Data deleted successfully";
                result.rows_affected = 1;

                if (value)
                {
                    KeyValuePair kvp;
                    kvp.key = delete_node->get_key();
                    kvp.value = *value;
                    result.data.push_back(kvp);
                }
            }
            else
            {
                if (txn_manager_)
                {
                    txn_manager_->abort_transaction(txn_id);
                }

                result.success = true;
                result.message = "Key not found for deletion";
                result.rows_affected = 0;
            }
        }
        catch (const std::exception &e)
        {
            if (txn_manager_)
            {
                txn_manager_->abort_transaction(txn_id);
            }

            result.message = "Delete error: " + std::string(e.what());
        }

        return result;
    }

    void QueryExecutor::begin_transaction()
    {
        if (txn_manager_)
        {
            txn_manager_->begin_transaction();
        }
    }

    void QueryExecutor::commit_transaction()
    {
        if (txn_manager_)
        {
            txn_manager_->commit_transaction(1);
        }
    }

    void QueryExecutor::rollback_transaction()
    {
        if (txn_manager_)
        {
            txn_manager_->abort_transaction(1);
        }
    }

    bool QueryExecutor::is_in_transaction() const
    {
        return false;
    }

} // namespace minidb
