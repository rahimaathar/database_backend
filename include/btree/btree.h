#pragma once

#include <memory>
#include <string>
#include <vector>
#include <optional>
#include <unordered_map>
#include "btree/node.h"
#include "storage/disk_manager.h"

namespace minidb
{

    class BTree
    {
    public:
        explicit BTree(std::shared_ptr<DiskManager> disk_manager);
        ~BTree();

      
        bool insert(const Key &key, const Value &value);
        std::optional<Value> get(const Key &key);
        bool remove(const Key &key);

     
        std::vector<KeyValuePair> range_query(const Key &start_key, const Key &end_key);
        std::vector<KeyValuePair> get_all();

        bool initialize();
        void shutdown();
        void clear();

        
        size_t size() const { return size_; }
        int height() const { return height_; }
        bool empty() const { return root_page_id_ == INVALID_PAGE_ID; }

        // Visualization
        std::shared_ptr<TreeNode> get_tree_structure() const;

        // Debug and maintenance
        bool validate_tree() const;
        void print_tree() const;
        bool compact_tree();

        // Private helper methods
        void print_node(PageId page_id, int depth) const;

    private:
        static constexpr PageId INVALID_PAGE_ID = 0;
        static constexpr PageId ROOT_PAGE_ID = 1;

        std::shared_ptr<DiskManager> disk_manager_;
        PageId root_page_id_;
        size_t size_;
        int height_;

        // Node management

        // Node management
        std::shared_ptr<BTreeNode> load_node(PageId page_id) const;
        bool save_node(PageId page_id, std::shared_ptr<BTreeNode> node);
        PageId allocate_node(bool is_leaf);
        void deallocate_node(PageId page_id);

        // Insert operations
        bool insert_internal(PageId page_id, const Key &key, const Value &value);
        std::shared_ptr<BTreeNode> split_node(std::shared_ptr<BTreeNode> node);
        void insert_in_parent(PageId old_page_id, const Key &key, PageId new_page_id);

        // Delete operations
        bool remove_internal(PageId page_id, const Key &key);
        void handle_underflow(PageId page_id);
        void merge_nodes(PageId left_page_id, PageId right_page_id);
        void redistribute_nodes(PageId left_page_id, PageId right_page_id, bool from_left);

        // Search operations
        std::optional<Value> search_internal(PageId page_id, const Key &key);
        PageId find_leaf(const Key &key);

        // Utility functions
        std::shared_ptr<LeafNode> get_leftmost_leaf();
        std::shared_ptr<LeafNode> get_rightmost_leaf();
        void update_height();

        // Tree structure building
        std::shared_ptr<TreeNode> build_tree_structure(PageId page_id, int level) const;
        void collect_all_leaf_data(PageId page_id, std::vector<KeyValuePair> &result) const;
    };

} // namespace minidb
