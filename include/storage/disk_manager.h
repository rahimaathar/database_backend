#pragma once

#include <string>
#include <vector>
#include <memory>
#include <fstream>
#include <mutex>
#include "common/types.h"
#include "common/constants.h"

namespace minidb
{

    class DiskManager
    {
    public:
        explicit DiskManager(const std::string &data_file = DATA_FILE);
        ~DiskManager();

        // File operations
        bool initialize();
        void shutdown();

        // Page operations
        bool read_page(PageId page_id, std::vector<uint8_t> &buffer);
        bool write_page(PageId page_id, const std::vector<uint8_t> &buffer, bool mutex_already_held = false);
        PageId allocate_page();
        void deallocate_page(PageId page_id);

        // File management
        bool create_file(const std::string &filename);
        bool delete_file(const std::string &filename);
        bool file_exists(const std::string &filename);

        // Metadata operations
        bool save_metadata(const std::string &metadata);
        bool load_metadata(std::string &metadata);

        // Utility functions
        uint64_t get_file_size() const;
        bool is_open() const;
        void flush();

    private:
        std::string data_file_path_;
        std::string metadata_file_path_;
        mutable std::fstream data_file_;
        mutable std::fstream metadata_file_;
        mutable std::mutex file_mutex_;
        uint64_t next_page_id_;
        bool initialized_;

        bool open_files();
        void close_files();
        bool write_page_header(PageId page_id, uint32_t data_size);
        bool read_page_header(PageId page_id, uint32_t &data_size);
    };

} // namespace minidb
