#include "storage/disk_manager.h"
#include "common/constants.h"
#include <iostream>
#include <filesystem>
#include <cstring>

namespace minidb
{

    DiskManager::DiskManager(const std::string &data_file)
        : data_file_path_(data_file),
          metadata_file_path_(METADATA_FILE),
          next_page_id_(1),
          initialized_(false)
    {
    }

    DiskManager::~DiskManager()
    {
        shutdown();
    }

    bool DiskManager::initialize()
    {
        if (initialized_)
        {
            return true;
        }

        std::filesystem::create_directories("data");
        std::filesystem::create_directories("logs");

        if (!open_files())
        {
            return false;
        }

        initialized_ = true;
        return true;
    }

    void DiskManager::shutdown()
    {
        if (initialized_)
        {
            close_files();
            initialized_ = false;
        }
    }

    bool DiskManager::read_page(PageId page_id, std::vector<uint8_t> &buffer)
    {
        if (!initialized_) return false;

        std::lock_guard<std::mutex> lock(file_mutex_);
        uint64_t offset = page_id * PAGE_SIZE;

        data_file_.seekg(offset);
        if (data_file_.fail()) return false;

        buffer.resize(PAGE_SIZE);
        data_file_.read(reinterpret_cast<char *>(buffer.data()), PAGE_SIZE);
        return data_file_.gcount() == PAGE_SIZE;
    }

    bool DiskManager::write_page(PageId page_id, const std::vector<uint8_t> &buffer, bool mutex_already_held)
    {
        if (!initialized_) return false;

        std::unique_ptr<std::lock_guard<std::mutex>> lock;
        if (!mutex_already_held) {
            lock = std::make_unique<std::lock_guard<std::mutex>>(file_mutex_);
        }

        uint64_t offset = page_id * PAGE_SIZE;
        data_file_.seekp(offset);
        if (data_file_.fail()) return false;

        data_file_.write(reinterpret_cast<const char *>(buffer.data()), buffer.size());
        data_file_.flush();
        return !data_file_.fail();
    }

    PageId DiskManager::allocate_page()
    {
        if (!initialized_)
        {
            return 0;
        }

        std::lock_guard<std::mutex> lock(file_mutex_);

        PageId page_id = next_page_id_++;

        std::vector<uint8_t> buffer(PAGE_SIZE, 0);
        if (!write_page(page_id, buffer, true))
        {
            return 0;
        }

        return page_id;
    }

    void DiskManager::deallocate_page(PageId page_id)
    {
        (void)page_id;
    }

    bool DiskManager::create_file(const std::string &filename)
    {
        std::ofstream file(filename);
        return file.good();
    }

    bool DiskManager::delete_file(const std::string &filename)
    {
        return std::filesystem::remove(filename);
    }

    bool DiskManager::file_exists(const std::string &filename)
    {
        return std::filesystem::exists(filename);
    }

    bool DiskManager::save_metadata(const std::string &metadata)
    {
        if (!initialized_)
        {
            return false;
        }

        std::lock_guard<std::mutex> lock(file_mutex_);

        metadata_file_.seekp(0);
        metadata_file_.write(metadata.c_str(), metadata.length());
        metadata_file_.flush();

        return !metadata_file_.fail();
    }

    bool DiskManager::load_metadata(std::string &metadata)
    {
        if (!initialized_)
        {
            return false;
        }

        std::lock_guard<std::mutex> lock(file_mutex_);

        metadata_file_.seekg(0);
        std::getline(metadata_file_, metadata);

        return !metadata_file_.fail();
    }

    uint64_t DiskManager::get_file_size() const
    {
        if (!initialized_)
        {
            return 0;
        }

        std::lock_guard<std::mutex> lock(file_mutex_);

        auto current_pos = data_file_.tellg();
        data_file_.seekg(0, std::ios::end);
        auto size = data_file_.tellg();
        data_file_.seekg(current_pos);

        return static_cast<uint64_t>(size);
    }

    bool DiskManager::is_open() const
    {
        return initialized_ && data_file_.is_open();
    }

    void DiskManager::flush()
    {
        if (initialized_)
        {
            std::lock_guard<std::mutex> lock(file_mutex_);
            data_file_.flush();
            metadata_file_.flush();
        }
    }

    bool DiskManager::open_files()
    {
        data_file_.open(data_file_path_, std::ios::binary | std::ios::in | std::ios::out);
        if (!data_file_.is_open())
        {
            data_file_.open(data_file_path_, std::ios::binary | std::ios::out);
            data_file_.close();
            data_file_.open(data_file_path_, std::ios::binary | std::ios::in | std::ios::out);

            if (!data_file_.is_open())
            {
                std::cerr << "Failed to open data file: " << data_file_path_ << std::endl;
                return false;
            }
        }

        metadata_file_.open(metadata_file_path_, std::ios::binary | std::ios::in | std::ios::out);
        if (!metadata_file_.is_open())
        {
            metadata_file_.open(metadata_file_path_, std::ios::binary | std::ios::out);
            metadata_file_.close();
            metadata_file_.open(metadata_file_path_, std::ios::binary | std::ios::in | std::ios::out);

            if (!metadata_file_.is_open())
            {
                std::cerr << "Failed to open metadata file: " << metadata_file_path_ << std::endl;
                return false;
            }
        }

        return true;
    }

    void DiskManager::close_files()
    {
        if (data_file_.is_open())
        {
            data_file_.close();
        }

        if (metadata_file_.is_open())
        {
            metadata_file_.close();
        }
    }


} // namespace minidb
