#include <iostream>
#include <memory>
#include <signal.h>
#include <thread>
#include <chrono>
#include <cstdlib>

#include "storage/disk_manager.h"
#include "btree/btree.h"
#include "query/executor.h"
#include "api/http_server.h"
#include "common/constants.h"

using namespace minidb;

std::shared_ptr<HTTPServer> g_server;
std::shared_ptr<QueryExecutor> g_executor;
std::shared_ptr<BTree> g_btree;
std::shared_ptr<DiskManager> g_disk_manager;

void signal_handler(int signal)
{
    std::cout << "Shutting down..." << std::endl;
    if (g_server) g_server->stop();
    if (g_btree) g_btree->shutdown();
    if (g_disk_manager) g_disk_manager->shutdown();
    exit(0);
}

bool initialize_components()
{
    std::cout << "Starting database..." << std::endl;
    
    g_disk_manager = std::make_shared<DiskManager>();
    if (!g_disk_manager->initialize()) {
        std::cerr << "Failed to init disk manager" << std::endl;
        return false;
    }

    g_btree = std::make_shared<BTree>(g_disk_manager);
    if (!g_btree->initialize()) {
        std::cerr << "Failed to init btree" << std::endl;
        return false;
    }

    g_executor = std::make_shared<QueryExecutor>(g_btree);
    g_server = std::make_shared<HTTPServer>(g_executor, g_btree);

    std::cout << "Database ready!" << std::endl;
    return true;
}


void print_banner(uint16_t port = DEFAULT_PORT)
{
    std::cout << "Database Server on port " << port << std::endl;
}

int main(int argc, char *argv[])
{
    uint16_t port = DEFAULT_PORT;
    
    const char* env_port = std::getenv("PORT");
    if (env_port != nullptr) {
        port = static_cast<uint16_t>(std::stoi(env_port));
    }

    print_banner(port);
    signal(SIGINT, signal_handler);

    if (!initialize_components()) {
        std::cerr << "Failed to start" << std::endl;
        return 1;
    }

    if (!g_server->start()) {
        std::cerr << "Failed to start server" << std::endl;
        return 1;
    }

    std::cout << "Server running on port " << port << std::endl;
    std::cout << "Endpoints: /insert, /get/:key, /query, /tree, /health, /stats" << std::endl;

    while (g_server->is_running()) {
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
    }

    return 0;
}
