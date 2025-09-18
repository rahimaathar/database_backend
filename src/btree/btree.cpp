#include "btree/btree.h"
#include "btree/node.h"
#include "storage/disk_manager.h"
#include <iostream>
#include <algorithm>

namespace minidb
{

    BTree::BTree(std::shared_ptr<DiskManager> disk_manager)
        : disk_manager_(disk_manager), root_page_id_(INVALID_PAGE_ID), size_(0), height_(0)
    {
    }

    BTree::~BTree()
    {
        shutdown();
    }

    bool BTree::insert(const Key &key, const Value &value)
    {
        if (!disk_manager_) return false;

        if (empty()) {
            root_page_id_ = allocate_node(true);
            if (root_page_id_ == INVALID_PAGE_ID) return false;

            auto root = std::make_shared<LeafNode>(root_page_id_);
            root->insert(key, value);
            if (!save_node(root_page_id_, root)) return false;

            size_ = 1;
            height_ = 1;
            return true;
        }

        PageId leaf_page_id = find_leaf(key);
        auto leaf = load_node(leaf_page_id);
        if (!leaf || !leaf->is_leaf()) return false;

        auto leaf_node = std::static_pointer_cast<LeafNode>(leaf);

        if (!leaf_node->is_full()) {
            leaf_node->insert(key, value);
            if (!save_node(leaf_page_id, leaf_node)) return false;
            size_++;
            return true;
        } else {
            leaf_node->insert(key, value);
            auto new_leaf = leaf_node->split();

            PageId new_page_id = allocate_node(true);
            if (new_page_id == INVALID_PAGE_ID) return false;
            new_leaf->set_page_id(new_page_id);

            if (!save_node(leaf_page_id, leaf_node) || !save_node(new_page_id, new_leaf)) {
                return false;
            }

            Key split_key = new_leaf->get_keys()[0];
            insert_in_parent(leaf_page_id, split_key, new_page_id);
            size_++;
            return true;
        }
    }

    std::optional<Value> BTree::get(const Key &key)
    {
        if (empty()) return std::nullopt;

        PageId leaf_page_id = find_leaf(key);
        auto leaf = load_node(leaf_page_id);
        if (!leaf || !leaf->is_leaf()) return std::nullopt;

        auto leaf_node = std::static_pointer_cast<LeafNode>(leaf);
        return leaf_node->get(key);
    }

    bool BTree::remove(const Key &key)
    {
        if (empty())
        {
            return false;
        }

        PageId leaf_page_id = find_leaf(key);
        auto leaf = load_node(leaf_page_id);

        if (!leaf || !leaf->is_leaf())
        {
            return false;
        }

        auto leaf_node = std::static_pointer_cast<LeafNode>(leaf);

        if (!leaf_node->remove(key))
        {
            return false;
        }

        if (!save_node(leaf_page_id, leaf_node))
        {
            return false;
        }

        size_--;

        if (leaf_node->is_underflow() && leaf_page_id != root_page_id_)
        {
            handle_underflow(leaf_page_id);
        }

        return true;
    }

    std::vector<KeyValuePair> BTree::range_query(const Key &start_key, const Key &end_key)
    {
        std::vector<KeyValuePair> result;

        if (empty())
        {
            return result;
        }

        PageId leaf_page_id = find_leaf(start_key);
        auto leaf = load_node(leaf_page_id);

        if (!leaf || !leaf->is_leaf())
        {
            return result;
        }

        auto leaf_node = std::static_pointer_cast<LeafNode>(leaf);

        while (leaf_node)
        {
            const auto &keys = leaf_node->get_keys();
            const auto &values = leaf_node->get_values();

            for (size_t i = 0; i < keys.size(); ++i)
            {
                if (keys[i] >= start_key && keys[i] <= end_key)
                {
                    result.push_back({keys[i], values[i]});
                }
                else if (keys[i] > end_key)
                {
                    return result;
                }
            }

            leaf_node = leaf_node->get_next();
        }

        return result;
    }

    std::vector<KeyValuePair> BTree::get_all()
    {
        std::vector<KeyValuePair> result;

        if (empty())
        {
            return result;
        }

        collect_all_leaf_data(root_page_id_, result);

        return result;
    }

    void BTree::collect_all_leaf_data(PageId page_id, std::vector<KeyValuePair> &result) const
    {
        auto node = load_node(page_id);
        if (!node)
        {
            return;
        }

        if (node->is_leaf())
        {
            auto leaf_node = std::static_pointer_cast<LeafNode>(node);
            const auto &keys = leaf_node->get_keys();
            const auto &values = leaf_node->get_values();

            for (size_t i = 0; i < keys.size(); ++i)
            {
                result.push_back({keys[i], values[i]});
            }
        }
        else
        {
            auto internal_node = std::static_pointer_cast<InternalNode>(node);
            const auto &children = internal_node->get_children();

            for (PageId child_page_id : children)
            {
                collect_all_leaf_data(child_page_id, result);
            }
        }
    }

    bool BTree::initialize()
    {
        if (!disk_manager_)
        {
            return false;
        }

        std::string metadata;
        if (disk_manager_->load_metadata(metadata))
        {
            size_t pos = 0;

            size_t eq_pos = metadata.find('=', pos);
            if (eq_pos != std::string::npos)
            {
                size_t comma_pos = metadata.find(',', eq_pos);
                if (comma_pos != std::string::npos)
                {
                    root_page_id_ = std::stoull(metadata.substr(eq_pos + 1, comma_pos - eq_pos - 1));
                    pos = comma_pos + 1;
                }
            }

            eq_pos = metadata.find('=', pos);
            if (eq_pos != std::string::npos)
            {
                size_t comma_pos = metadata.find(',', eq_pos);
                if (comma_pos != std::string::npos)
                {
                    size_ = std::stoull(metadata.substr(eq_pos + 1, comma_pos - eq_pos - 1));
                    pos = comma_pos + 1;
                }
            }

            eq_pos = metadata.find('=', pos);
            if (eq_pos != std::string::npos)
            {
                height_ = std::stoi(metadata.substr(eq_pos + 1));
            }
        }

        return true;
    }

    void BTree::shutdown()
    {
        if (disk_manager_)
        {
            std::string metadata = "root_page_id=" + std::to_string(root_page_id_) +
                                   ",size=" + std::to_string(size_) +
                                   ",height=" + std::to_string(height_);
            disk_manager_->save_metadata(metadata);
        }
    }

    void BTree::clear()
    {
        root_page_id_ = INVALID_PAGE_ID;
        size_ = 0;
        height_ = 0;
    }

    std::shared_ptr<TreeNode> BTree::get_tree_structure() const
    {
        auto root = std::make_shared<TreeNode>();

        if (empty())
        {
            root->type = NodeType::LEAF;
            root->is_leaf = true;
            root->level = 0;
            return root;
        }

        return build_tree_structure(root_page_id_, 0);
    }

    bool BTree::validate_tree() const
    {
        if (empty())
        {
            return true;
        }

        auto root = load_node(root_page_id_);
        return root != nullptr;
    }

    void BTree::print_tree() const
    {
        std::cout << "B+ Tree (size: " << size_ << ", height: " << height_ << ")" << std::endl;

        if (!empty())
        {
            print_node(root_page_id_, 0);
        }
    }

    bool BTree::compact_tree()
    {
        return true;
    }

    std::shared_ptr<BTreeNode> BTree::load_node(PageId page_id) const
    {
        if (!disk_manager_ || page_id == INVALID_PAGE_ID)
        {
            return nullptr;
        }

        std::vector<uint8_t> buffer;
        if (!disk_manager_->read_page(page_id, buffer))
        {
            return nullptr;
        }

        if (buffer.size() < 1)
        {
            return nullptr;
        }

        uint8_t node_type = buffer[0];
        std::shared_ptr<BTreeNode> node;

        if (node_type == static_cast<uint8_t>(NodeType::LEAF))
        {
            node = std::make_shared<LeafNode>(page_id);
        }
        else if (node_type == static_cast<uint8_t>(NodeType::INTERNAL))
        {
            node = std::make_shared<InternalNode>(page_id);
        }
        else
        {
            return nullptr;
        }

        if (!node->deserialize(buffer))
        {
            return nullptr;
        }

        return node;
    }

    bool BTree::save_node(PageId page_id, std::shared_ptr<BTreeNode> node)
    {
        if (!disk_manager_ || !node)
        {
            return false;
        }

        auto data = node->serialize();
        bool result = disk_manager_->write_page(page_id, data);
        return result;
    }

    PageId BTree::allocate_node(bool is_leaf)
    {
        if (!disk_manager_)
        {
            return INVALID_PAGE_ID;
        }

        PageId page_id = disk_manager_->allocate_page();
        return page_id;
    }

    void BTree::deallocate_node(PageId page_id)
    {
        if (disk_manager_)
        {
            disk_manager_->deallocate_page(page_id);
        }
    }

    bool BTree::insert_internal(PageId page_id, const Key &key, const Value &value)
    {
        auto node = load_node(page_id);
        if (!node)
        {
            return false;
        }

        if (node->is_leaf())
        {
            auto leaf_node = std::static_pointer_cast<LeafNode>(node);
            return leaf_node->insert(key, value);
        }
        else
        {
            auto internal_node = std::static_pointer_cast<InternalNode>(node);

            size_t child_index = 0;
            const auto &keys = internal_node->get_keys();

            for (size_t i = 0; i < keys.size(); ++i)
            {
                if (key < keys[i])
                {
                    break;
                }
                child_index = i + 1;
            }

            PageId child_page_id = internal_node->get_child(child_index);
            return insert_internal(child_page_id, key, value);
        }
    }

    void BTree::insert_in_parent(PageId old_page_id, const Key &key, PageId new_page_id)
    {
        if (old_page_id == root_page_id_) {
            PageId new_root_page_id = allocate_node(false);
            if (new_root_page_id == INVALID_PAGE_ID) return;

            auto new_root = std::make_shared<InternalNode>(new_root_page_id);
            new_root->insert_child(0, old_page_id);
            new_root->insert_child(1, new_page_id);
            new_root->insert(key, "");

            if (!save_node(new_root_page_id, new_root)) return;

            root_page_id_ = new_root_page_id;
            height_++;
        }
    }

    void BTree::handle_underflow(PageId page_id)
    {
        (void)page_id;
    }

    PageId BTree::find_leaf(const Key &key)
    {
        if (empty())
        {
            return INVALID_PAGE_ID;
        }

        PageId current_page_id = root_page_id_;

        while (true)
        {
            auto node = load_node(current_page_id);
            if (!node)
            {
                return INVALID_PAGE_ID;
            }

            if (node->is_leaf())
            {
                return current_page_id;
            }

            auto internal_node = std::static_pointer_cast<InternalNode>(node);

            size_t child_index = 0;
            const auto &keys = internal_node->get_keys();

            for (size_t i = 0; i < keys.size(); ++i)
            {
                if (key < keys[i])
                {
                    break;
                }
                child_index = i + 1;
            }

            current_page_id = internal_node->get_child(child_index);
        }
    }


    std::shared_ptr<TreeNode> BTree::build_tree_structure(PageId page_id, int level) const
    {
        auto node = std::make_shared<TreeNode>();
        node->level = level;

        auto btree_node = load_node(page_id);
        if (!btree_node)
        {
            return node;
        }

        node->type = btree_node->get_type();
        node->is_leaf = btree_node->is_leaf();

        const auto &keys = btree_node->get_keys();
        const size_t max_keys = 20;
        size_t key_count = std::min(keys.size(), max_keys);

        for (size_t i = 0; i < key_count; ++i)
        {
            node->keys.push_back(keys[i]);
        }

        if (btree_node->is_leaf())
        {
            auto leaf_node = std::static_pointer_cast<LeafNode>(btree_node);
            const auto &values = leaf_node->get_values();
            size_t value_count = std::min(values.size(), max_keys);

            for (size_t i = 0; i < value_count; ++i)
            {
                node->values.push_back(values[i]);
            }
        }
        else
        {
            auto internal_node = std::static_pointer_cast<InternalNode>(btree_node);
            const auto &children = internal_node->get_children();

            const size_t max_children = 5;
            size_t child_count = std::min(children.size(), max_children);

            for (size_t i = 0; i < child_count; ++i)
            {
                auto child_node = build_tree_structure(children[i], level + 1);
                node->children.push_back(child_node);
            }
        }

        return node;
    }

    void BTree::print_node(PageId page_id, int depth) const
    {
        std::string indent(depth * 2, ' ');

        auto node = load_node(page_id);
        if (!node)
        {
            std::cout << indent << "NULL" << std::endl;
            return;
        }

        node->print();

        if (!node->is_leaf())
        {
            auto internal_node = std::static_pointer_cast<InternalNode>(node);
            const auto &children = internal_node->get_children();

            for (PageId child_page_id : children)
            {
                print_node(child_page_id, depth + 1);
            }
        }
    }

} // namespace minidb
