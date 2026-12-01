/* ===========================================================================
   structures.h -- the Week 6 build.

   Four hand-written structures. No standard-library container lives inside
   any of them. Ownership is one direction only: unique_ptr down the chain or
   into the children, and a raw non-owning pointer up to a parent where one is
   needed. Owning both ways would close a cycle that never frees.

   Traversal takes a plain function pointer and a context pointer. That keeps
   the walk itself in the .cpp where it is measured, and it keeps the header
   free of anything that could hide a container.
   =========================================================================== */
#ifndef DD_STRUCTURES_H
#define DD_STRUCTURES_H

#include <cstddef>
#include <memory>

/* ---------------------------------------------------------------------------
   InventoryList -- singly linked, ordered by insertion at the front.
   --------------------------------------------------------------------------- */
struct InventoryItem {
    char name[24];
    int  quantity;
    int  value;
};

using ItemVisitor = void (*)(const InventoryItem& item, void* context);

class InventoryList {
public:
    InventoryList() = default;
    ~InventoryList();                       /* iterative, not recursive */
    InventoryList(const InventoryList&) = delete;
    InventoryList& operator=(const InventoryList&) = delete;
    InventoryList(InventoryList&&) noexcept = default;
    InventoryList& operator=(InventoryList&&) noexcept = default;

    void push_front(const InventoryItem& item);
    bool remove(const char* name);

    const InventoryItem* find(const char* name) const;
    InventoryItem*       find(const char* name);

    void traverse(ItemVisitor visit, void* context) const;

    std::size_t size()  const { return size_; }
    bool        empty() const { return head_ == nullptr; }
    void        clear();

private:
    struct Node {
        InventoryItem          value;
        std::unique_ptr<Node>  next;
        explicit Node(const InventoryItem& v) : value(v), next(nullptr) {}
    };

    std::unique_ptr<Node> head_;
    std::size_t           size_ = 0;
};

/* ---------------------------------------------------------------------------
   ActionStack -- LIFO undo of combat actions. The most recent action is the
   one undone first, and undo_last_n(n) undoes up to n of them.
   --------------------------------------------------------------------------- */
struct CombatAction {
    int  kind;              /* 1 attack, 2 defend, 3 item */
    char target[24];
    int  amount;
};

using ActionVisitor = void (*)(const CombatAction& action, void* context);

class ActionStack {
public:
    ActionStack() = default;
    ~ActionStack();
    ActionStack(const ActionStack&) = delete;
    ActionStack& operator=(const ActionStack&) = delete;
    ActionStack(ActionStack&&) noexcept = default;
    ActionStack& operator=(ActionStack&&) noexcept = default;

    void push(const CombatAction& action);
    bool pop(CombatAction* out);
    bool top(CombatAction* out) const;
    std::size_t undo_last_n(std::size_t n);

    /* The most recent action of that kind, or null if there is none. */
    const CombatAction* find(int kind) const;

    void traverse(ActionVisitor visit, void* context) const;

    std::size_t size()  const { return size_; }
    bool        empty() const { return top_ == nullptr; }
    void        clear();

private:
    struct Node {
        CombatAction           value;
        std::unique_ptr<Node>  next;
        explicit Node(const CombatAction& v) : value(v), next(nullptr) {}
    };

    std::unique_ptr<Node> top_;
    std::size_t           size_ = 0;
};

/* ---------------------------------------------------------------------------
   TurnQueue -- FIFO initiative order. The caller enqueues in initiative
   order; the queue hands them back in that order. The tail pointer is a raw
   observer so enqueue stays O(1) instead of walking the list.
   --------------------------------------------------------------------------- */
struct TurnEntry {
    char name[24];
    int  initiative;
};

using TurnVisitor = void (*)(const TurnEntry& entry, void* context);

class TurnQueue {
public:
    TurnQueue() = default;
    ~TurnQueue();
    TurnQueue(const TurnQueue&) = delete;
    TurnQueue& operator=(const TurnQueue&) = delete;
    TurnQueue(TurnQueue&&) noexcept = default;
    TurnQueue& operator=(TurnQueue&&) noexcept = default;

    void enqueue(const TurnEntry& entry);
    bool dequeue(TurnEntry* out);
    bool front(TurnEntry* out) const;

    const TurnEntry* find(const char* name) const;

    void traverse(TurnVisitor visit, void* context) const;

    std::size_t size()  const { return size_; }
    bool        empty() const { return head_ == nullptr; }
    void        clear();

private:
    struct Node {
        TurnEntry              value;
        std::unique_ptr<Node>  next;
        explicit Node(const TurnEntry& v) : value(v), next(nullptr) {}
    };

    std::unique_ptr<Node> head_;
    Node*                 tail_ = nullptr;   /* non-owning observer */
    std::size_t           size_ = 0;
};

/* ---------------------------------------------------------------------------
   SkillTree -- an unbalanced BST keyed by an integer skill id. Each node
   owns its children; parent is a raw, non-owning observer. In-order
   traversal is implemented twice, recursively and with an explicit stack.
   --------------------------------------------------------------------------- */
struct SkillNode {
    int   key;
    char  label[24];

    std::unique_ptr<SkillNode> left;
    std::unique_ptr<SkillNode> right;

    SkillNode* parent = nullptr;   /* non-owning */

    SkillNode(int key, const char* label);
};

using SkillVisitor = void (*)(const SkillNode& node, void* context);

class SkillTree {
public:
    SkillTree() = default;
    ~SkillTree();                          /* iterative teardown */
    SkillTree(const SkillTree&) = delete;
    SkillTree& operator=(const SkillTree&) = delete;
    SkillTree(SkillTree&&) noexcept = default;
    SkillTree& operator=(SkillTree&&) noexcept = default;

    bool insert(int key, const char* label);   /* false on a duplicate key */
    const SkillNode* find(int key) const;
    SkillNode*       find(int key);

    void in_order_recursive(SkillVisitor visit, void* context) const;
    void in_order_iterative(SkillVisitor visit, void* context) const;

    int         height() const;                /* iterative; never recurses */
    std::size_t size()   const { return size_; }
    bool        empty()  const { return root_ == nullptr; }
    void        clear();

private:
    std::unique_ptr<SkillNode> root_;
    std::size_t                size_ = 0;
};

#endif // DD_STRUCTURES_H
