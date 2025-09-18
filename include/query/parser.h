#pragma once

#include <string>
#include <vector>
#include <memory>
#include "common/types.h"

namespace minidb
{

    // Token types for parsing
    enum class TokenType
    {
        KEYWORD,
        IDENTIFIER,
        STRING,
        NUMBER,
        OPERATOR,
        PUNCTUATION,
        END_OF_FILE
    };

    // Token structure
    struct Token
    {
        TokenType type;
        std::string value;
        size_t line;
        size_t column;

        Token(TokenType t, const std::string &v, size_t l = 0, size_t c = 0)
            : type(t), value(v), line(l), column(c) {}
    };

    // AST node types
    enum class ASTNodeType
    {
        INSERT,
        SELECT,
        GET,
        DELETE,
        CREATE_TABLE,
        DROP_TABLE,
        LITERAL,
        IDENTIFIER,
        BINARY_OP
    };

    // Abstract Syntax Tree node
    class ASTNode
    {
    public:
        explicit ASTNode(ASTNodeType type);
        virtual ~ASTNode() = default;

        ASTNodeType get_type() const { return type_; }
        virtual std::string to_string() const = 0;

    protected:
        ASTNodeType type_;
    };

    // Insert statement
    class InsertNode : public ASTNode
    {
    public:
        InsertNode(const std::string &table_name, const Key &key, const Value &value);

        const std::string &get_table_name() const { return table_name_; }
        const Key &get_key() const { return key_; }
        const Value &get_value() const { return value_; }

        std::string to_string() const override;

    private:
        std::string table_name_;
        Key key_;
        Value value_;
    };

    // Select statement
    class SelectNode : public ASTNode
    {
    public:
        SelectNode(const std::string &table_name, const std::string &key = "");

        const std::string &get_table_name() const { return table_name_; }
        const std::string &get_key() const { return key_; }
        bool is_range_query() const { return key_.empty(); }

        std::string to_string() const override;

    private:
        std::string table_name_;
        std::string key_;
    };

    // Get statement
    class GetNode : public ASTNode
    {
    public:
        explicit GetNode(const std::string &key);

        const std::string &get_key() const { return key_; }
        std::string to_string() const override;

    private:
        std::string key_;
    };

    // Delete statement
    class DeleteNode : public ASTNode
    {
    public:
        DeleteNode(const std::string &table_name, const std::string &key);

        const std::string &get_table_name() const { return table_name_; }
        const std::string &get_key() const { return key_; }
        std::string to_string() const override;

    private:
        std::string table_name_;
        std::string key_;
    };

    // SQL Parser
    class SQLParser
    {
    public:
        explicit SQLParser(const std::string &query);

        // Main parsing method
        std::shared_ptr<ASTNode> parse();

        // Error handling
        bool has_error() const { return !error_message_.empty(); }
        const std::string &get_error() const { return error_message_; }
        size_t get_error_line() const { return error_line_; }
        size_t get_error_column() const { return error_column_; }

    private:
        std::string query_;
        std::vector<Token> tokens_;
        size_t current_token_;
        std::string error_message_;
        size_t error_line_;
        size_t error_column_;

        // Tokenization
        void tokenize();
        void add_token(TokenType type, const std::string &value, size_t line, size_t column);
        bool is_keyword(const std::string &word) const;
        bool is_operator(char c) const;
        bool is_punctuation(char c) const;

        // Parsing methods
        std::shared_ptr<ASTNode> parse_statement();
        std::shared_ptr<ASTNode> parse_insert();
        std::shared_ptr<ASTNode> parse_select();
        std::shared_ptr<ASTNode> parse_get();
        std::shared_ptr<ASTNode> parse_delete();
        std::shared_ptr<ASTNode> parse_create_table();
        std::shared_ptr<ASTNode> parse_drop_table();

        // Helper methods
        Token current_token() const;
        Token peek_token() const;
        bool match(TokenType type);
        bool match_keyword(const std::string &keyword);
        void advance();
        void expect(TokenType type, const std::string &message);
        void expect_keyword(const std::string &keyword, const std::string &message);

        // Error reporting
        void report_error(const std::string &message);
        void report_error_at_token(const std::string &message, const Token &token);

        // String parsing
        std::string parse_string_literal();
        std::string parse_identifier();
    };

} // namespace minidb
