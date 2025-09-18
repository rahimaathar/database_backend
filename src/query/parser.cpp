#include "query/parser.h"
#include <iostream>
#include <algorithm>
#include <cctype>
#include <sstream>
#include <sstream>

namespace minidb
{

    ASTNode::ASTNode(ASTNodeType type) : type_(type)
    {
    }

    InsertNode::InsertNode(const std::string &table_name, const Key &key, const Value &value)
        : ASTNode(ASTNodeType::INSERT), table_name_(table_name), key_(key), value_(value)
    {
    }

    std::string InsertNode::to_string() const
    {
        return "INSERT INTO " + table_name_ + " VALUES ('" + key_ + "', '" + value_ + "')";
    }

    SelectNode::SelectNode(const std::string &table_name, const std::string &key)
        : ASTNode(ASTNodeType::SELECT), table_name_(table_name), key_(key)
    {
    }

    std::string SelectNode::to_string() const
    {
        if (key_.empty())
        {
            return "SELECT * FROM " + table_name_;
        }
        return "SELECT * FROM " + table_name_ + " WHERE key = '" + key_ + "'";
    }

    // GetNode implementation
    GetNode::GetNode(const std::string &key)
        : ASTNode(ASTNodeType::GET), key_(key)
    {
    }

    std::string GetNode::to_string() const
    {
        return "GET '" + key_ + "'";
    }

    // DeleteNode implementation
    DeleteNode::DeleteNode(const std::string &table_name, const std::string &key)
        : ASTNode(ASTNodeType::DELETE), table_name_(table_name), key_(key)
    {
    }

    std::string DeleteNode::to_string() const
    {
        return "DELETE FROM " + table_name_ + " WHERE key = '" + key_ + "'";
    }

    // SQLParser implementation
    SQLParser::SQLParser(const std::string &query)
        : query_(query), current_token_(0), error_line_(0), error_column_(0)
    {
    }

    std::shared_ptr<ASTNode> SQLParser::parse()
    {
        tokenize();

        if (has_error())
        {
            return nullptr;
        }

        return parse_statement();
    }

    void SQLParser::tokenize()
    {
        tokens_.clear();
        current_token_ = 0;

        size_t pos = 0;
        size_t line = 1;
        size_t column = 1;

        while (pos < query_.length())
        {
            char c = query_[pos];

            // Skip whitespace
            if (std::isspace(c))
            {
                if (c == '\n')
                {
                    line++;
                    column = 1;
                }
                else
                {
                    column++;
                }
                pos++;
                continue;
            }

            // Handle string literals
            if (c == '\'' || c == '"')
            {
                char quote = c;
                size_t start_pos = pos;
                size_t start_column = column;
                pos++;
                column++;

                std::string value;
                while (pos < query_.length() && query_[pos] != quote)
                {
                    if (query_[pos] == '\\' && pos + 1 < query_.length())
                    {
                        pos += 2; // Skip escaped character
                        column += 2;
                    }
                    else
                    {
                        value += query_[pos];
                        pos++;
                        column++;
                    }
                }

                if (pos >= query_.length())
                {
                    report_error("Unterminated string literal");
                    return;
                }

                add_token(TokenType::STRING, value, line, start_column);
                pos++;
                column++;
                continue;
            }

            // Handle punctuation
            if (is_punctuation(c))
            {
                add_token(TokenType::PUNCTUATION, std::string(1, c), line, column);
                pos++;
                column++;
                continue;
            }

            // Handle operators
            if (is_operator(c))
            {
                add_token(TokenType::OPERATOR, std::string(1, c), line, column);
                pos++;
                column++;
                continue;
            }

            // Handle identifiers and keywords
            if (std::isalpha(c) || c == '_')
            {
                size_t start_pos = pos;
                size_t start_column = column;

                while (pos < query_.length() && (std::isalnum(query_[pos]) || query_[pos] == '_'))
                {
                    pos++;
                    column++;
                }

                std::string value = query_.substr(start_pos, pos - start_pos);
                std::string upper_value = value;
                std::transform(upper_value.begin(), upper_value.end(), upper_value.begin(), ::toupper);

                if (is_keyword(upper_value))
                {
                    add_token(TokenType::KEYWORD, upper_value, line, start_column);
                }
                else
                {
                    add_token(TokenType::IDENTIFIER, value, line, start_column);
                }
                continue;
            }

            // Handle numbers
            if (std::isdigit(c))
            {
                size_t start_pos = pos;
                size_t start_column = column;

                while (pos < query_.length() && std::isdigit(query_[pos]))
                {
                    pos++;
                    column++;
                }

                std::string value = query_.substr(start_pos, pos - start_pos);
                add_token(TokenType::NUMBER, value, line, start_column);
                continue;
            }

            // Unknown character
            report_error("Unknown character: " + std::string(1, c));
            return;
        }

        add_token(TokenType::END_OF_FILE, "", line, column);
    }

    void SQLParser::add_token(TokenType type, const std::string &value, size_t line, size_t column)
    {
        tokens_.emplace_back(type, value, line, column);
    }

    bool SQLParser::is_keyword(const std::string &word) const
    {
        static const std::vector<std::string> keywords = {
            "INSERT", "INTO", "VALUES", "SELECT", "FROM", "WHERE", "GET", "DELETE"};

        std::string upper_word = word;
        std::transform(upper_word.begin(), upper_word.end(), upper_word.begin(), ::toupper);

        return std::find(keywords.begin(), keywords.end(), upper_word) != keywords.end();
    }

    bool SQLParser::is_operator(char c) const
    {
        return c == '=' || c == '<' || c == '>' || c == '!';
    }

    bool SQLParser::is_punctuation(char c) const
    {
        return c == ',' || c == ';' || c == '(' || c == ')' || c == '\'' || c == '*';
    }

    std::shared_ptr<ASTNode> SQLParser::parse_statement()
    {
        Token token = current_token();

        if (token.type == TokenType::KEYWORD)
        {
            if (token.value == "INSERT")
            {
                return parse_insert();
            }
            else if (token.value == "SELECT")
            {
                return parse_select();
            }
            else if (token.value == "GET")
            {
                return parse_get();
            }
            else if (token.value == "DELETE")
            {
                return parse_delete();
            }
        }

        report_error("Unexpected token: " + token.value);
        return nullptr;
    }

    std::shared_ptr<ASTNode> SQLParser::parse_insert()
    {
        // Simple INSERT parsing
        advance(); // consume INSERT

        if (!match_keyword("INTO"))
        {
            report_error("Expected INTO after INSERT");
            return nullptr;
        }

        // No need to advance() here since match_keyword already did it

        if (current_token().type != TokenType::IDENTIFIER)
        {
            report_error("Expected table name, got: " + current_token().value);
            return nullptr;
        }

        std::string table_name = current_token().value;
        advance(); // consume table name

        if (!match_keyword("VALUES"))
        {
            report_error("Expected VALUES");
            return nullptr;
        }

        // No need to advance() here since match_keyword already did it

        if (current_token().type != TokenType::PUNCTUATION || current_token().value != "(")
        {
            report_error("Expected (");
            return nullptr;
        }

        advance(); // consume (

        if (current_token().type != TokenType::STRING)
        {
            report_error("Expected key string, got: " + current_token().value);
            return nullptr;
        }

        std::string key = current_token().value;
        advance(); // consume key

        if (current_token().type != TokenType::PUNCTUATION || current_token().value != ",")
        {
            report_error("Expected ,");
            return nullptr;
        }

        advance(); // consume ,

        if (current_token().type != TokenType::STRING)
        {
            report_error("Expected value string, got: " + current_token().value);
            return nullptr;
        }

        std::string value = current_token().value;
        advance(); // consume value

        if (current_token().type != TokenType::PUNCTUATION || current_token().value != ")")
        {
            report_error("Expected )");
            return nullptr;
        }

        advance(); // consume )

        return std::make_shared<InsertNode>(table_name, key, value);
    }

    std::shared_ptr<ASTNode> SQLParser::parse_select()
    {
        advance(); // consume SELECT

        // Handle SELECT * FROM table
        if (current_token().type == TokenType::PUNCTUATION && current_token().value == "*")
        {
            advance(); // consume *
        }

        if (!match_keyword("FROM"))
        {
            report_error("Expected FROM after SELECT");
            return nullptr;
        }

        // No need to advance() here since match_keyword already did it

        if (current_token().type != TokenType::IDENTIFIER)
        {
            report_error("Expected table name");
            return nullptr;
        }

        std::string table_name = current_token().value;
        advance(); // consume table name

        std::string key;
        if (current_token().type == TokenType::KEYWORD && current_token().value == "WHERE")
        {
            advance(); // consume WHERE

            if (current_token().type != TokenType::IDENTIFIER || current_token().value != "key")
            {
                report_error("Expected 'key' in WHERE clause");
                return nullptr;
            }

            advance(); // consume key

            if (current_token().type != TokenType::OPERATOR || current_token().value != "=")
            {
                report_error("Expected = in WHERE clause");
                return nullptr;
            }

            advance(); // consume =

            if (current_token().type != TokenType::STRING)
            {
                report_error("Expected key value");
                return nullptr;
            }

            key = current_token().value;
            advance(); // consume key value
        }

        return std::make_shared<SelectNode>(table_name, key);
    }

    std::shared_ptr<ASTNode> SQLParser::parse_get()
    {
        advance(); // consume GET

        if (current_token().type != TokenType::STRING)
        {
            report_error("Expected key string");
            return nullptr;
        }

        std::string key = current_token().value;
        advance(); // consume key

        return std::make_shared<GetNode>(key);
    }

    std::shared_ptr<ASTNode> SQLParser::parse_delete()
    {
        advance(); // consume DELETE

        if (!match_keyword("FROM"))
        {
            report_error("Expected FROM after DELETE");
            return nullptr;
        }

        // No need to advance() here since match_keyword already did it

        if (current_token().type != TokenType::IDENTIFIER)
        {
            report_error("Expected table name");
            return nullptr;
        }

        std::string table_name = current_token().value;
        advance(); // consume table name

        if (!match_keyword("WHERE"))
        {
            report_error("Expected WHERE clause");
            return nullptr;
        }

        // No need to advance() here since match_keyword already did it

        if (current_token().type != TokenType::IDENTIFIER || current_token().value != "key")
        {
            report_error("Expected 'key' in WHERE clause");
            return nullptr;
        }

        advance(); // consume key

        if (current_token().type != TokenType::OPERATOR || current_token().value != "=")
        {
            report_error("Expected = in WHERE clause");
            return nullptr;
        }

        advance(); // consume =

        if (current_token().type != TokenType::STRING)
        {
            report_error("Expected key value");
            return nullptr;
        }

        std::string key = current_token().value;
        advance(); // consume key value

        return std::make_shared<DeleteNode>(table_name, key);
    }

    std::shared_ptr<ASTNode> SQLParser::parse_create_table()
    {
        // Stub implementation
        return nullptr;
    }

    std::shared_ptr<ASTNode> SQLParser::parse_drop_table()
    {
        // Stub implementation
        return nullptr;
    }

    Token SQLParser::current_token() const
    {
        if (current_token_ < tokens_.size())
        {
            return tokens_[current_token_];
        }
        return Token(TokenType::END_OF_FILE, "", 0, 0);
    }

    Token SQLParser::peek_token() const
    {
        if (current_token_ + 1 < tokens_.size())
        {
            return tokens_[current_token_ + 1];
        }
        return Token(TokenType::END_OF_FILE, "", 0, 0);
    }

    bool SQLParser::match(TokenType type)
    {
        if (current_token().type == type)
        {
            advance();
            return true;
        }
        return false;
    }

    bool SQLParser::match_keyword(const std::string &keyword)
    {
        if (current_token().type == TokenType::KEYWORD &&
            current_token().value == keyword)
        {
            advance();
            return true;
        }
        return false;
    }

    void SQLParser::advance()
    {
        current_token_++;
    }

    void SQLParser::expect(TokenType type, const std::string &message)
    {
        if (!match(type))
        {
            report_error(message);
        }
    }

    void SQLParser::expect_keyword(const std::string &keyword, const std::string &message)
    {
        if (!match_keyword(keyword))
        {
            report_error(message);
        }
    }

    void SQLParser::report_error(const std::string &message)
    {
        error_message_ = message;
        if (current_token_ < tokens_.size())
        {
            error_line_ = tokens_[current_token_].line;
            error_column_ = tokens_[current_token_].column;
        }
    }

    void SQLParser::report_error_at_token(const std::string &message, const Token &token)
    {
        error_message_ = message;
        error_line_ = token.line;
        error_column_ = token.column;
    }

    std::string SQLParser::parse_identifier()
    {
        // Simple identifier parsing
        std::string result;
        std::istringstream stream(query_);
        char c;

        while (stream.get(c) && (std::isalnum(c) || c == '_'))
        {
            result += c;
        }

        return result;
    }

} // namespace minidb
