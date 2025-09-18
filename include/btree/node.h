#pragma once

#include <memory>
#include <string>
#include <vector>
#include <optional>
#include "common/types.h"

namespace minidb
{

    // Forward declarations
    class BTreeNode;
    class LeafNode;
    class InternalNode;

    // Base B+ Tree node class
    class BTreeNode : public std::enable_shared_from_this<BTreeNode>
    {
    public:
        explicit BTreeNode(NodeType type, PageId page_id = 0);
        virtual ~BTreeNode() = default;

        // Core operations
        virtual bool insert(const Key &key, const Value &value) = 0;
        virtual std::optional<Value> get(const Key &key) const = 0;
        virtual bool remove(const Key &key) = 0;

        // Node management
        virtual std::shared_ptr<BTreeNode> split() = 0;
        virtual bool is_full() const = 0;
        virtual bool is_underflow() const = 0;
        virtual size_t size() const = 0;

        // Serialization
        virtual std::vector<uint8_t> serialize() const = 0;
        virtual bool deserialize(const std::vector<uint8_t> &data) = 0;

        // Getters
        NodeType get_type() const { return type_; }
        PageId get_page_id() const { return page_id_; }
        void set_page_id(PageId page_id) { page_id_ = page_id; }
        bool is_leaf() const { return type_ == NodeType::LEAF; }

        // Key operations
        const std::vector<Key> &get_keys() const { return keys_; }
        void set_keys(const std::vector<Key> &keys) { keys_ = keys; }

        // Utility
        virtual void print() const = 0;

    protected:
        NodeType type_;
        PageId page_id_;
        std::vector<Key> keys_;
        // B+ Tree order definition
        // Order m: each internal node can have at most m children
        // Each leaf node can hold at most m-1 keys
        static constexpr size_t TREE_ORDER = 3;                        // Order 3 B+ tree
        static constexpr size_t MAX_KEYS = TREE_ORDER - 1;             // m-1 keys per leaf
        static constexpr size_t MAX_CHILDREN = TREE_ORDER;             // m children per internal node
        static constexpr size_t MIN_KEYS = (MAX_KEYS + 1) / 2;         // ⌈(m-1)/2⌉ minimum keys
        static constexpr size_t MIN_CHILDREN = (MAX_CHILDREN + 1) / 2; // ⌈m/2⌉ minimum children
    };

    // Leaf node for storing key-value pairs
    class LeafNode : public BTreeNode
    {
    public:
        explicit LeafNode(PageId page_id = 0);
        ~LeafNode() override = default;

        // Core operations
        bool insert(const Key &key, const Value &value) override;
        std::optional<Value> get(const Key &key) const override;
        bool remove(const Key &key) override;

        // Node management
        std::shared_ptr<BTreeNode> split() override;
        bool is_full() const override;
        bool is_underflow() const override;
        size_t size() const override;

        // Serialization
        std::vector<uint8_t> serialize() const override;
        bool deserialize(const std::vector<uint8_t> &data) override;

        // Leaf-specific operations
        std::shared_ptr<LeafNode> get_next() const { return next_; }
        void set_next(std::shared_ptr<LeafNode> next) { next_ = next; }
        std::shared_ptr<LeafNode> get_prev() const { return prev_; }
        void set_prev(std::shared_ptr<LeafNode> prev) { prev_ = prev; }

        // Value operations
        const std::vector<Value> &get_values() const { return values_; }
        void set_values(const std::vector<Value> &values) { values_ = values; }

        // Utility
        void print() const override;

    private:
        std::vector<Value> values_;
        std::shared_ptr<LeafNode> next_;
        std::shared_ptr<LeafNode> prev_;
        static constexpr size_t MAX_VALUES = MAX_KEYS; // Same as MAX_KEYS for leaf nodes
    };

    // Internal node for storing keys and child pointers
    class InternalNode : public BTreeNode
    {
    public:
        explicit InternalNode(PageId page_id = 0);
        ~InternalNode() override = default;

        // Core operations
        bool insert(const Key &key, const Value &value) override;
        std::optional<Value> get(const Key &key) const override;
        bool remove(const Key &key) override;

        // Node management
        std::shared_ptr<BTreeNode> split() override;
        bool is_full() const override;
        bool is_underflow() const override;
        size_t size() const override;

        // Serialization
        std::vector<uint8_t> serialize() const override;
        bool deserialize(const std::vector<uint8_t> &data) override;

        // Child operations
        const std::vector<PageId> &get_children() const { return children_; }
        void set_children(const std::vector<PageId> &children) { children_ = children; }
        PageId get_child(size_t index) const;
        void set_child(size_t index, PageId page_id);
        void insert_child(size_t index, PageId page_id);
        void remove_child(size_t index);

        // Utility
        void print() const override;

    private:
        std::vector<PageId> children_;
        // Uses MAX_CHILDREN from base class (TREE_ORDER)
    };

} // namespace minidb
