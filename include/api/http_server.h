#pragma once

#include <memory>
#include <string>
#include <functional>
#include <unordered_map>
#include "query/executor.h"
#include "btree/btree.h"
#include "common/constants.h"

namespace minidb
{

    struct HTTPRequest
    {
        std::string method;
        std::string path;
        std::string body;
        std::unordered_map<std::string, std::string> headers;
        std::unordered_map<std::string, std::string> query_params;
    };

 
    struct HTTPResponse
    {
        int status_code;
        std::string body;
        std::unordered_map<std::string, std::string> headers;

        HTTPResponse() : status_code(200) {}
        HTTPResponse(int code, const std::string &b) : status_code(code), body(b) {}
    };

 
    using RouteHandler = std::function<HTTPResponse(const HTTPRequest &)>;
    class HTTPServer
    {
    public:
        HTTPServer(std::shared_ptr<QueryExecutor> executor,
                   std::shared_ptr<BTree> btree,
                   uint16_t port = DEFAULT_PORT,
                   const std::string &host = DEFAULT_HOST);
        ~HTTPServer();

 
        bool start();
        void stop();
        bool is_running() const { return running_; }
        void register_routes();

        HTTPResponse handle_insert(const HTTPRequest &request);
        HTTPResponse handle_get(const HTTPRequest &request);
        HTTPResponse handle_query(const HTTPRequest &request);
        HTTPResponse handle_tree(const HTTPRequest &request);
        HTTPResponse handle_health(const HTTPRequest &request);
        HTTPResponse handle_stats(const HTTPRequest &request);

        
        std::string serialize_response(const HTTPResponse &response) const;
        HTTPRequest parse_request(const std::string &raw_request) const;
        std::string json_error(const std::string &message, int status_code = 400) const;
        std::string json_success(const std::string &message, const std::string &data = "") const;

    private:
        std::shared_ptr<QueryExecutor> executor_;
        std::shared_ptr<BTree> btree_;
        uint16_t port_;
        std::string host_;
        bool running_;

        
        std::unordered_map<std::string, RouteHandler> routes_;
        void setup_routes();
        HTTPResponse handle_404(const HTTPRequest &request);
        HTTPResponse handle_500(const HTTPRequest &request);

        std::string serialize_key_value_pair(const KeyValuePair &kv) const;
        std::string serialize_tree_node(const TreeNode &node) const;
        std::string serialize_query_result(const QueryResult &result) const;

        
        std::string extract_path_param(const std::string &path, const std::string &pattern) const;
        std::unordered_map<std::string, std::string> parse_query_string(const std::string &query) const;
        std::unordered_map<std::string, std::string> parse_headers(const std::string &headers) const;

        void add_cors_headers(HTTPResponse &response) const;
        bool validate_content_type(const HTTPRequest &request, const std::string &expected_type) const;
    };

} 
