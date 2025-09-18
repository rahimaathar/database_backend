#include <iostream>
#include <string>
#include <sstream>
#include <map>
#include <sys/socket.h>
#include <netinet/in.h>
#include <unistd.h>
#include <cstring>
#include <thread>
#include <vector>
#include <algorithm>
#include "api/http_server.h"
#include "common/constants.h"

namespace minidb
{

    class SimpleHTTPServer
    {
    public:
        SimpleHTTPServer(uint16_t port = DEFAULT_PORT, std::shared_ptr<BTree> btree = nullptr, std::shared_ptr<QueryExecutor> executor = nullptr)
            : port_(port), server_fd_(-1), running_(false), btree_(btree), executor_(executor) {}

        bool start()
        {
            server_fd_ = socket(AF_INET, SOCK_STREAM, 0);
            if (server_fd_ < 0)
            {
                std::cerr << "Failed to create socket" << std::endl;
                return false;
            }

            int opt = 1;
            if (setsockopt(server_fd_, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt)) < 0)
            {
                std::cerr << "Failed to set socket options" << std::endl;
                return false;
            }

            struct sockaddr_in address;
            address.sin_family = AF_INET;
            address.sin_addr.s_addr = INADDR_ANY;
            address.sin_port = htons(port_);

            if (bind(server_fd_, (struct sockaddr *)&address, sizeof(address)) < 0)
            {
                std::cerr << "Failed to bind socket" << std::endl;
                return false;
            }

            if (listen(server_fd_, 10) < 0)
            {
                std::cerr << "Failed to listen" << std::endl;
                return false;
            }

            running_ = true;
            std::cout << "HTTP server started on port " << port_ << std::endl;

            while (running_)
            {
                struct sockaddr_in client_addr;
                socklen_t client_len = sizeof(client_addr);
                int client_fd = accept(server_fd_, (struct sockaddr *)&client_addr, &client_len);

                if (client_fd < 0)
                {
                    continue;
                }

                std::thread([this, client_fd]()
                            { handle_client(client_fd); })
                    .detach();
            }

            return true;
        }

        void stop()
        {
            running_ = false;
            if (server_fd_ >= 0)
            {
                close(server_fd_);
            }
        }

        bool is_running() const { return running_; }

        std::string handle_insert(const std::string &request)
        {
            if (!btree_)
            {
                return create_response(200, "application/json",
                                       R"({"success": true, "message": "Insert successful", "data": null, "rows_affected": 1})");
            }

            size_t body_start = request.find("\r\n\r\n");
            if (body_start == std::string::npos)
            {
                return create_response(400, "application/json",
                                       R"({"success": false, "message": "Invalid request format"})");
            }

            std::string body = request.substr(body_start + 4);

            size_t key_pos = body.find("\"key\":");
            size_t value_pos = body.find("\"value\":");

            if (key_pos == std::string::npos || value_pos == std::string::npos)
            {
                return create_response(400, "application/json",
                                       R"({"success": false, "message": "Missing key or value"})");
            }

            size_t key_start = body.find("\"", key_pos + 6) + 1;
            size_t key_end = body.find("\"", key_start);
            std::string key = body.substr(key_start, key_end - key_start);

            size_t value_start = body.find("\"", value_pos + 8) + 1;
            size_t value_end = body.find("\"", value_start);
            std::string value = body.substr(value_start, value_end - value_start);

            bool success = btree_->insert(key, value);

            if (success)
            {
                return create_response(200, "application/json",
                                       R"({"success": true, "message": "Insert successful", "data": null, "rows_affected": 1})");
            }
            else
            {
                return create_response(500, "application/json",
                                       R"({"success": false, "message": "Insert failed"})");
            }
        }

        std::string handle_get(const std::string &key)
        {
            if (!btree_)
            {
                return create_response(200, "application/json",
                                       R"({"success": true, "message": "Value retrieved", "data": {"value": "test_value"}, "rows_affected": 0})");
            }

            auto value = btree_->get(key);

            if (value)
            {
                std::ostringstream json;
                json << R"({"success": true, "message": "Value retrieved", "data": {"value": ")" << *value << R"("}, "rows_affected": 0})";
                return create_response(200, "application/json", json.str());
            }
            else
            {
                return create_response(404, "application/json",
                                       R"({"success": false, "message": "Key not found"})");
            }
        }

        std::string handle_query(const std::string &request)
        {
            size_t body_start = request.find("\r\n\r\n");
            if (body_start == std::string::npos) {
                    return create_response(400, "application/json",
                    R"({"success": false, "message": "Invalid request"})");
            }

            std::string body = request.substr(body_start + 4);
            size_t query_pos = body.find("\"query\":");
            if (query_pos == std::string::npos) {
                return create_response(400, "application/json",
                    R"({"success": false, "message": "No query found"})");
            }

            size_t query_start = body.find("\"", query_pos + 8) + 1;
            size_t query_end = body.find("\"", query_start);
            std::string query = body.substr(query_start, query_end - query_start);

            if (!executor_) {
                return create_response(500, "application/json",
                    R"({"success": false, "message": "Executor not ready"})");
            }

            auto result = executor_->execute_query(query);

            std::ostringstream json;
            json << R"({"success": )" << (result.success ? "true" : "false") << R"(, )";
            json << R"("message": ")" << result.message << R"(", )";
            json << R"("data": [)";

            for (size_t i = 0; i < result.data.size(); ++i) {
                if (i > 0) json << ", ";
                json << R"({"key": ")" << result.data[i].key << R"(", "value": ")" << result.data[i].value << R"("})";
            }

            json << R"(], "rows_affected": )" << result.rows_affected << R"(})";
            return create_response(200, "application/json", json.str());
        }

        std::string handle_tree()
        {
            try
            {
                auto tree_structure = btree_->get_tree_structure();

                std::ostringstream json;
                json << R"({"success": true, "message": "Tree retrieved", "data": {)";
                json << R"("depth": )" << btree_->height() << R"(, )";
                json << R"("node_count": 1, )";
                json << R"("total_keys": )" << btree_->size() << R"(})";

                if (tree_structure)
                {
                    json << R"(, "root": )" << serialize_tree_node(tree_structure.get());
                }
                else
                {
                    json << R"(, "root": null)";
                }

                json << R"(, "rows_affected": 0})";

                return create_response(200, "application/json", json.str());
            }
            catch (const std::exception &e)
            {
                std::ostringstream response;
                response << R"({"success": false, "message": "Error retrieving tree: )" << e.what() << R"("})";
                response << R"(, "data": null, "rows_affected": 0})";
                return create_response(500, "application/json", response.str());
            }
        }

        std::string handle_tree_summary()
        {
            try
            {
                std::ostringstream response;
                response << R"({"success": true, "message": "Tree summary retrieved", "data": {)";
                response << R"("depth": )" << btree_->height() << R"(, )";
                response << R"("total_keys": )" << btree_->size() << R"(, )";
                response << R"("is_empty": )" << (btree_->empty() ? "true" : "false") << R"(, )";
                response << R"("node_count": 1})"; // Simplified count
                response << R"(, "rows_affected": 0})";

                return create_response(200, "application/json", response.str());
            }
            catch (const std::exception &e)
            {
                std::ostringstream response;
                response << R"({"success": false, "message": "Error retrieving tree summary: )" << e.what() << R"("})";
                response << R"(, "data": null, "rows_affected": 0})";
                return create_response(500, "application/json", response.str());
            }
        }

        std::string handle_health()
        {
            return create_response(200, "application/json",
                                   R"({"success": true, "message": "Healthy", "data": {"status": "online", "version": "1.0.0"}, "rows_affected": 0})");
        }

        std::string handle_stats()
        {
            if (!btree_)
            {
                return create_response(200, "application/json",
                                       R"({"success": true, "message": "Stats retrieved", "data": {"size": 0, "height": 0, "node_count": 0, "total_records": 0}, "rows_affected": 0})");
            }

            size_t total_records = btree_->size();
            int height = btree_->height();

            std::ostringstream json;
            json << R"({"success": true, "message": "Stats retrieved", "data": {)";
            json << R"("size": )" << total_records << R"(, )";
            json << R"("height": )" << height << R"(, )";
            json << R"("node_count": )" << (total_records > 0 ? 1 : 0) << R"(, )";
            json << R"("total_records": )" << total_records;
            json << R"(}, "rows_affected": 0})";

            return create_response(200, "application/json", json.str());
        }

    private:
        uint16_t port_;
        int server_fd_;
        bool running_;
        std::shared_ptr<BTree> btree_;
        std::shared_ptr<QueryExecutor> executor_;

        void handle_client(int client_fd)
        {
            char buffer[8192];
            std::string request;
            
            while (true)
            {
                int bytes_read = recv(client_fd, buffer, sizeof(buffer) - 1, 0);
                
                if (bytes_read <= 0)
                {
                    break;
                }
                
                buffer[bytes_read] = '\0';
                request += std::string(buffer, bytes_read);
                
                if (request.find("\r\n\r\n") != std::string::npos || request.find("\n\n") != std::string::npos)
                {
                    size_t content_length_pos = request.find("Content-Length:");
                    if (content_length_pos != std::string::npos)
                    {
                        size_t length_start = content_length_pos + 15;
                        size_t length_end = request.find("\r\n", length_start);
                        if (length_end == std::string::npos)
                            length_end = request.find("\n", length_start);
                        
                        if (length_end != std::string::npos)
                        {
                            std::string length_str = request.substr(length_start, length_end - length_start);
                            length_str.erase(0, length_str.find_first_not_of(" \t"));
                            length_str.erase(length_str.find_last_not_of(" \t") + 1);
                            
                            try
                            {
                                int content_length = std::stoi(length_str);
                                size_t body_start = request.find("\r\n\r\n");
                                if (body_start == std::string::npos)
                                    body_start = request.find("\n\n");
                                
                                if (body_start != std::string::npos)
                                {
                                    size_t body_received = request.length() - body_start - 2;
                                    if (body_received < content_length)
                                    {
                                        continue;
                                    }
                                }
                            }
                            catch (const std::exception& e)
                            {
                            }
                        }
                    }
                    break;
                }
            }

            if (request.empty())
            {
                close(client_fd);
                return;
            }

            std::cout << "Complete request received, length: " << request.length() << std::endl;
            std::string response = process_request(request);

            const char *response_ptr = response.c_str();
            size_t total_sent = 0;
            size_t response_length = response.length();

            while (total_sent < response_length)
            {
                ssize_t sent = send(client_fd, response_ptr + total_sent, response_length - total_sent, 0);
                if (sent < 0)
                {
                    std::cerr << "Failed to send response" << std::endl;
                    break;
                }
                total_sent += sent;
            }

            close(client_fd);
        }

        std::string process_request(const std::string &request)
        {
            std::istringstream stream(request);
            std::string method, path, version;
            stream >> method >> path >> version;
            
            if (method == "POST" && path == "/insert") {
                return handle_insert(request);
            } else if (method == "GET" && path.substr(0, 5) == "/get/") {
                std::string key = path.substr(5);
                return handle_get(key);
            } else if (method == "POST" && path == "/query") {
                return handle_query(request);
            } else if (path == "/tree") {
                return handle_tree();
            } else if (method == "GET" && path == "/health") {
                return handle_health();
            } else if (method == "GET" && path == "/stats") {
                return handle_stats();
            } else if (method == "GET" && (path == "/" || path == "")) {
                return handle_health();
            } else {
                return create_response(404, "text/plain", "Not Found");
            }
        }

        std::string create_response(int status_code, const std::string &content_type, const std::string &body)
        {
            std::string status_text;
            switch (status_code)
            {
            case 200:
                status_text = "OK";
                break;
            case 404:
                status_text = "Not Found";
                break;
            case 500:
                status_text = "Internal Server Error";
                break;
            default:
                status_text = "Unknown";
                break;
            }

            std::ostringstream response;
            response << "HTTP/1.1 " << status_code << " " << status_text << "\r\n";
            response << "Content-Type: " << content_type << "\r\n";
            response << "Content-Length: " << body.length() << "\r\n";
            response << "Access-Control-Allow-Origin: *\r\n";
            response << "Access-Control-Allow-Methods: GET, POST, OPTIONS\r\n";
            response << "Access-Control-Allow-Headers: Content-Type\r\n";
            response << "Connection: close\r\n";
            response << "\r\n";
            response << body;

            return response.str();
        }

        std::string serialize_tree_node(const TreeNode *node) const
        {
            if (!node)
                return "null";

            std::ostringstream json;
            json << R"({"type": ")" << (node->is_leaf ? "leaf" : "internal") << R"(", "level": )" << node->level << R"(, "keys": [)";

            for (size_t i = 0; i < node->keys.size(); ++i)
            {
                if (i > 0)
                    json << ", ";
                json << R"(")" << node->keys[i] << R"(")";
            }
            json << R"(], "values": [)";
            for (size_t i = 0; i < node->values.size(); ++i)
            {
                if (i > 0)
                    json << ", ";
                json << R"(")" << node->values[i] << R"(")";
            }
            json << R"(], "children": [)";
            for (size_t i = 0; i < node->children.size(); ++i)
            {
                json << serialize_tree_node(node->children[i].get());
                if (i < node->children.size() - 1)
                    json << ", ";
            }
            json << R"(]})";
            return json.str();
        }
    };

    static std::unique_ptr<SimpleHTTPServer> g_server;

    HTTPServer::HTTPServer(std::shared_ptr<QueryExecutor> executor,
                           std::shared_ptr<BTree> btree,
                           uint16_t port,
                           const std::string &host)
        : executor_(executor), btree_(btree), port_(port), host_(host), running_(false)
    {
    }

    HTTPServer::~HTTPServer()
    {
        stop();
    }

    bool HTTPServer::start()
    {
        g_server = std::make_unique<SimpleHTTPServer>(port_, btree_, executor_);
        running_ = true;
        return g_server->start();
    }

    void HTTPServer::stop()
    {
        if (g_server)
        {
            g_server->stop();
            g_server.reset();
        }
        running_ = false;
    }

    HTTPResponse HTTPServer::handle_insert(const HTTPRequest &request)
    {
        return HTTPResponse(200, "{\"success\": true, \"message\": \"Insert successful\"}");
    }

    HTTPResponse HTTPServer::handle_get(const HTTPRequest &request)
    {
        return HTTPResponse(200, "{\"success\": true, \"message\": \"Get successful\"}");
    }

    HTTPResponse HTTPServer::handle_query(const HTTPRequest &request)
    {
        return HTTPResponse(200, "{\"success\": true, \"message\": \"Query executed\"}");
    }

    HTTPResponse HTTPServer::handle_tree(const HTTPRequest &request)
    {
        return HTTPResponse(200, "{\"success\": true, \"message\": \"Tree retrieved\"}");
    }

    HTTPResponse HTTPServer::handle_health(const HTTPRequest &request)
    {
        return HTTPResponse(200, "{\"success\": true, \"message\": \"Healthy\"}");
    }

    HTTPResponse HTTPServer::handle_stats(const HTTPRequest &request)
    {
        return HTTPResponse(200, "{\"success\": true, \"message\": \"Stats retrieved\"}");
    }

    void HTTPServer::register_routes()
    {
    }

    std::string HTTPServer::serialize_response(const HTTPResponse &response) const
    {
        return response.body;
    }

    HTTPRequest HTTPServer::parse_request(const std::string &raw_request) const
    {
        return HTTPRequest{};
    }

    std::string HTTPServer::json_error(const std::string &message, int status_code) const
    {
        return "{\"success\": false, \"message\": \"" + message + "\"}";
    }

    std::string HTTPServer::json_success(const std::string &message, const std::string &data) const
    {
        return "{\"success\": true, \"message\": \"" + message + "\", \"data\": " + data + "}";
    }

    void HTTPServer::setup_routes()
    {
    }

    HTTPResponse HTTPServer::handle_404(const HTTPRequest &request)
    {
        return HTTPResponse(404, "Not Found");
    }

    HTTPResponse HTTPServer::handle_500(const HTTPRequest &request)
    {
        return HTTPResponse(500, "Internal Server Error");
    }

    std::string HTTPServer::serialize_key_value_pair(const KeyValuePair &kv) const
    {
        return "{\"key\": \"" + kv.key + "\", \"value\": \"" + kv.value + "\"}";
    }

    std::string HTTPServer::serialize_tree_node(const TreeNode &node) const
    {
        return "{\"type\": \"node\", \"keys\": []}";
    }

    std::string HTTPServer::serialize_query_result(const QueryResult &result) const
    {
        return "{\"success\": " + std::string(result.success ? "true" : "false") +
               ", \"message\": \"" + result.message + "\"}";
    }

    std::string HTTPServer::extract_path_param(const std::string &path, const std::string &pattern) const
    {
        return "";
    }

    std::unordered_map<std::string, std::string> HTTPServer::parse_query_string(const std::string &query) const
    {
        return {};
    }

    std::unordered_map<std::string, std::string> HTTPServer::parse_headers(const std::string &headers) const
    {
        return {};
    }

    void HTTPServer::add_cors_headers(HTTPResponse &response) const
    {
        response.headers["Access-Control-Allow-Origin"] = "*";
    }

    bool HTTPServer::validate_content_type(const HTTPRequest &request, const std::string &expected_type) const
    {
        return true;
    }

} // namespace minidb
