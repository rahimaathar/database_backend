#include "btree/node.h"
#include <iostream>
#include <algorithm>
#include <cstring>

namespace minidb
{

    BTreeNode::BTreeNode(NodeType type, PageId page_id)
        : type_(type), page_id_(page_id)
    {
    }

    LeafNode::LeafNode(PageId page_id)
        : BTreeNode(NodeType::LEAF, page_id), next_(nullptr), prev_(nullptr)
    {
    }

    bool LeafNode::insert(const Key &key, const Value &value)
    {
        auto it = std::lower_bound(keys_.begin(), keys_.end(), key);
        size_t index = std::distance(keys_.begin(), it);

        if (it != keys_.end() && *it == key)
        {
            values_[index] = value;
            return true;
        }

        keys_.insert(keys_.begin() + index, key);
        values_.insert(values_.begin() + index, value);

        return true;
    }

    std::optional<Value> LeafNode::get(const Key &key) const
    {
        auto it = std::lower_bound(keys_.begin(), keys_.end(), key);
        if (it != keys_.end() && *it == key)
        {
            size_t index = std::distance(keys_.begin(), it);
            return values_[index];
        }
        return std::nullopt;
    }

    bool LeafNode::remove(const Key &key)
    {
        auto it = std::lower_bound(keys_.begin(), keys_.end(), key);
        if (it != keys_.end() && *it == key)
        {
            size_t index = std::distance(keys_.begin(), it);
            keys_.erase(keys_.begin() + index);
            values_.erase(values_.begin() + index);
            return true;
        }
        return false;
    }

    std::shared_ptr<BTreeNode> LeafNode::split()
    {
        auto new_leaf = std::make_shared<LeafNode>();

        size_t mid = keys_.size() / 2;

        new_leaf->keys_.assign(keys_.begin() + mid, keys_.end());
        new_leaf->values_.assign(values_.begin() + mid, values_.end());

        keys_.resize(mid);
        values_.resize(mid);

        new_leaf->next_ = next_;
        new_leaf->prev_ = std::static_pointer_cast<LeafNode>(shared_from_this());
        if (next_)
        {
            next_->prev_ = new_leaf;
        }
        next_ = new_leaf;

        return new_leaf;
    }

    bool LeafNode::is_full() const
    {
        return keys_.size() >= MAX_VALUES;
    }

    bool LeafNode::is_underflow() const
    {
        return keys_.size() < MIN_KEYS;
    }

    size_t LeafNode::size() const
    {
        return keys_.size();
    }

    std::vector<uint8_t> LeafNode::serialize() const
    {
        std::vector<uint8_t> data;

        uint8_t node_type = static_cast<uint8_t>(type_);
        uint64_t page_id = page_id_;
        uint32_t key_count = static_cast<uint32_t>(keys_.size());

        data.resize(sizeof(node_type) + sizeof(page_id) + sizeof(key_count));
        size_t offset = 0;

        std::memcpy(data.data() + offset, &node_type, sizeof(node_type));
        offset += sizeof(node_type);
        std::memcpy(data.data() + offset, &page_id, sizeof(page_id));
        offset += sizeof(page_id);
        std::memcpy(data.data() + offset, &key_count, sizeof(key_count));
        offset += sizeof(key_count);

        for (const auto &key : keys_)
        {
            uint32_t key_len = static_cast<uint32_t>(key.length());
            data.resize(data.size() + sizeof(key_len) + key_len);
            std::memcpy(data.data() + offset, &key_len, sizeof(key_len));
            offset += sizeof(key_len);
            std::memcpy(data.data() + offset, key.c_str(), key_len);
            offset += key_len;
        }

        for (const auto &value : values_)
        {
            uint32_t value_len = static_cast<uint32_t>(value.length());
            data.resize(data.size() + sizeof(value_len) + value_len);
            std::memcpy(data.data() + offset, &value_len, sizeof(value_len));
            offset += sizeof(value_len);
            std::memcpy(data.data() + offset, value.c_str(), value_len);
            offset += value_len;
        }

        return data;
    }

    bool LeafNode::deserialize(const std::vector<uint8_t> &data)
    {
        if (data.size() < 13) // Minimum header size
        {
            return false;
        }

        size_t offset = 0;

        uint8_t node_type;
        uint64_t page_id;
        uint32_t key_count;

        std::memcpy(&node_type, data.data() + offset, sizeof(node_type));
        offset += sizeof(node_type);
        std::memcpy(&page_id, data.data() + offset, sizeof(page_id));
        offset += sizeof(page_id);
        std::memcpy(&key_count, data.data() + offset, sizeof(key_count));
        offset += sizeof(key_count);

        if (node_type != static_cast<uint8_t>(NodeType::LEAF))
        {
            return false;
        }

        type_ = NodeType::LEAF;
        page_id_ = page_id;

        keys_.clear();
        values_.clear();

        for (uint32_t i = 0; i < key_count; ++i)
        {
            if (offset + sizeof(uint32_t) > data.size())
            {
                return false;
            }

            uint32_t key_len;
            std::memcpy(&key_len, data.data() + offset, sizeof(key_len));
            offset += sizeof(key_len);

            if (offset + key_len > data.size())
            {
                return false;
            }

            std::string key(reinterpret_cast<const char *>(data.data() + offset), key_len);
            keys_.push_back(key);
            offset += key_len;
        }

        for (uint32_t i = 0; i < key_count; ++i)
        {
            if (offset + sizeof(uint32_t) > data.size())
            {
                return false;
            }

            uint32_t value_len;
            std::memcpy(&value_len, data.data() + offset, sizeof(value_len));
            offset += sizeof(value_len);

            if (offset + value_len > data.size())
            {
                return false;
            }

            std::string value(reinterpret_cast<const char *>(data.data() + offset), value_len);
            values_.push_back(value);
            offset += value_len;
        }

        return true;
    }

    void LeafNode::print() const
    {
        std::cout << "Leaf Node (Page " << page_id_ << "): ";
        for (size_t i = 0; i < keys_.size(); ++i)
        {
            std::cout << "[" << keys_[i] << ":" << values_[i] << "] ";
        }
        std::cout << std::endl;
    }

    InternalNode::InternalNode(PageId page_id)
        : BTreeNode(NodeType::INTERNAL, page_id)
    {
    }

    bool InternalNode::insert(const Key &key, const Value &value)
    {
        auto it = std::lower_bound(keys_.begin(), keys_.end(), key);
        size_t index = std::distance(keys_.begin(), it);

        keys_.insert(keys_.begin() + index, key);

        return true;
    }

    std::optional<Value> InternalNode::get(const Key &key) const
    {
        return std::nullopt;
    }

    bool InternalNode::remove(const Key &key)
    {
        return false;
    }

    std::shared_ptr<BTreeNode> InternalNode::split()
    {
        auto new_internal = std::make_shared<InternalNode>();

        size_t mid = keys_.size() / 2;
        Key promoted_key = keys_[mid];

        new_internal->keys_.assign(keys_.begin() + mid + 1, keys_.end());
        new_internal->children_.assign(children_.begin() + mid + 1, children_.end());

        keys_.resize(mid);
        children_.resize(mid + 1);

        new_internal->keys_.insert(new_internal->keys_.begin(), promoted_key);

        return new_internal;
    }

    bool InternalNode::is_full() const
    {
        return children_.size() >= MAX_CHILDREN;
    }

    bool InternalNode::is_underflow() const
    {
        return children_.size() < MIN_CHILDREN;
    }

    size_t InternalNode::size() const
    {
        return keys_.size();
    }

    PageId InternalNode::get_child(size_t index) const
    {
        if (index < children_.size())
        {
            return children_[index];
        }
        return 0;
    }

    void InternalNode::set_child(size_t index, PageId page_id)
    {
        if (index < children_.size())
        {
            children_[index] = page_id;
        }
    }

    void InternalNode::insert_child(size_t index, PageId page_id)
    {
        if (index <= children_.size())
        {
            children_.insert(children_.begin() + index, page_id);
        }
    }

    void InternalNode::remove_child(size_t index)
    {
        if (index < children_.size())
        {
            children_.erase(children_.begin() + index);
        }
    }

    std::vector<uint8_t> InternalNode::serialize() const
    {
        std::vector<uint8_t> data;

        uint8_t node_type = static_cast<uint8_t>(type_);
        uint64_t page_id = page_id_;
        uint32_t key_count = static_cast<uint32_t>(keys_.size());

        data.resize(sizeof(node_type) + sizeof(page_id) + sizeof(key_count));
        size_t offset = 0;

        std::memcpy(data.data() + offset, &node_type, sizeof(node_type));
        offset += sizeof(node_type);
        std::memcpy(data.data() + offset, &page_id, sizeof(page_id));
        offset += sizeof(page_id);
        std::memcpy(data.data() + offset, &key_count, sizeof(key_count));
        offset += sizeof(key_count);

        for (const auto &key : keys_)
        {
            uint32_t key_len = static_cast<uint32_t>(key.length());
            data.resize(data.size() + sizeof(key_len) + key_len);
            std::memcpy(data.data() + offset, &key_len, sizeof(key_len));
            offset += sizeof(key_len);
            std::memcpy(data.data() + offset, key.c_str(), key_len);
            offset += key_len;
        }

        for (const auto &child : children_)
        {
            data.resize(data.size() + sizeof(child));
            std::memcpy(data.data() + offset, &child, sizeof(child));
            offset += sizeof(child);
        }

        return data;
    }

    bool InternalNode::deserialize(const std::vector<uint8_t> &data)
    {
        if (data.size() < 13) // Minimum header size
        {
            return false;
        }

        size_t offset = 0;

        uint8_t node_type;
        uint64_t page_id;
        uint32_t key_count;

        std::memcpy(&node_type, data.data() + offset, sizeof(node_type));
        offset += sizeof(node_type);
        std::memcpy(&page_id, data.data() + offset, sizeof(page_id));
        offset += sizeof(page_id);
        std::memcpy(&key_count, data.data() + offset, sizeof(key_count));
        offset += sizeof(key_count);

        if (node_type != static_cast<uint8_t>(NodeType::INTERNAL))
        {
            return false;
        }

        type_ = NodeType::INTERNAL;
        page_id_ = page_id;

        keys_.clear();
        children_.clear();

        for (uint32_t i = 0; i < key_count; ++i)
        {
            if (offset + sizeof(uint32_t) > data.size())
            {
                return false;
            }

            uint32_t key_len;
            std::memcpy(&key_len, data.data() + offset, sizeof(key_len));
            offset += sizeof(key_len);

            if (offset + key_len > data.size())
            {
                return false;
            }

            std::string key(reinterpret_cast<const char *>(data.data() + offset), key_len);
            keys_.push_back(key);
            offset += key_len;
        }

        for (uint32_t i = 0; i <= key_count; ++i)
        {
            if (offset + sizeof(PageId) > data.size())
            {
                return false;
            }

            PageId child;
            std::memcpy(&child, data.data() + offset, sizeof(child));
            children_.push_back(child);
            offset += sizeof(child);
        }

        return true;
    }

    void InternalNode::print() const
    {
        std::cout << "Internal Node (Page " << page_id_ << "): ";
        for (size_t i = 0; i < keys_.size(); ++i)
        {
            std::cout << "[" << children_[i] << "] " << keys_[i] << " ";
        }
        if (!children_.empty())
        {
            std::cout << "[" << children_.back() << "]";
        }
        std::cout << std::endl;
    }

} // namespace minidb
