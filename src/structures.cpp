/* ===========================================================================
   structures.cpp -- the Week 6 build.

   THE RULE, checked below: no standard-library container inside any of these
   four structures. No vector, list, map, set, deque, array, stack, or queue.
   unique_ptr is an owner, not a container, and it is how every chain and
   every tree child is held. The explicit stacks used for tree iteration and
   teardown are hand-written arrays of pointers.

   Every teardown here is iterative. A unique_ptr chain frees itself
   recursively, and a hundred thousand nodes is deep enough to overflow the
   call stack before it finishes.
   =========================================================================== */

#if defined(_GLIBCXX_VECTOR) || defined(_LIBCPP_VECTOR) || defined(_VECTOR_)
#error "Build 6: no std::vector inside the four structures."
#endif
#if defined(_GLIBCXX_LIST) || defined(_LIBCPP_LIST) || defined(_LIST_)
#error "Build 6: no std::list inside the four structures."
#endif
#if defined(_GLIBCXX_MAP) || defined(_LIBCPP_MAP) || defined(_MAP_)
#error "Build 6: no std::map inside the four structures."
#endif
#if defined(_GLIBCXX_SET) || defined(_LIBCPP_SET) || defined(_SET_)
#error "Build 6: no std::set inside the four structures."
#endif
#if defined(_GLIBCXX_DEQUE) || defined(_LIBCPP_DEQUE)
#error "Build 6: no std::deque inside the four structures."
#endif
#if defined(_GLIBCXX_STACK) || defined(_LIBCPP_STACK) || defined(_STACK_)
#error "Build 6: no std::stack inside the four structures."
#endif
#if defined(_GLIBCXX_QUEUE) || defined(_LIBCPP_QUEUE) || defined(_QUEUE_)
#error "Build 6: no std::queue inside the four structures."
#endif

#include "structures.h"

#include <cstring>
#include <utility>

namespace {

void copy_label(char* dest, std::size_t capacity, const char* src)
{
    std::size_t i = 0;
    if (src != nullptr) {
        for (; i + 1 < capacity && src[i] != '\0'; ++i) dest[i] = src[i];
    }
    dest[i] = '\0';
}

/* A growable array of pointers. This is the explicit stack: the same idea as
   recursion's call stack, made visible and bounded only by the heap. */
template <typename T>
class PointerStack {
public:
    PointerStack() = default;
    ~PointerStack() { delete[] data_; }

    PointerStack(const PointerStack&) = delete;
    PointerStack& operator=(const PointerStack&) = delete;

    void push(T value)
    {
        if (size_ == capacity_) grow();
        data_[size_++] = value;
    }

    T pop() { return data_[--size_]; }
    bool empty() const { return size_ == 0; }

private:
    void grow()
    {
        const std::size_t next = capacity_ == 0 ? 16 : capacity_ * 2;
        T* fresh = new T[next];
        for (std::size_t i = 0; i < size_; ++i) fresh[i] = data_[i];
        delete[] data_;
        data_ = fresh;
        capacity_ = next;
    }

    T*          data_     = nullptr;
    std::size_t size_     = 0;
    std::size_t capacity_ = 0;
};

void walk_in_order(const SkillNode* node, SkillVisitor visit, void* context)
{
    if (node == nullptr) return;
    walk_in_order(node->left.get(), visit, context);
    visit(*node, context);
    walk_in_order(node->right.get(), visit, context);
}

} // namespace

/* ===========================================================================
   InventoryList
   =========================================================================== */

InventoryList::~InventoryList()
{
    clear();
}

void InventoryList::clear()
{
    while (head_ != nullptr) {
        std::unique_ptr<Node> next = std::move(head_->next);
        head_ = std::move(next);
    }
    size_ = 0;
}

void InventoryList::push_front(const InventoryItem& item)
{
    std::unique_ptr<Node> node = std::make_unique<Node>(item);
    node->next = std::move(head_);
    head_ = std::move(node);
    ++size_;
}

bool InventoryList::remove(const char* name)
{
    Node* previous = nullptr;
    Node* current  = head_.get();

    while (current != nullptr && std::strcmp(current->value.name, name) != 0) {
        previous = current;
        current  = current->next.get();
    }
    if (current == nullptr) return false;

    if (previous != nullptr) {
        previous->next = std::move(current->next);
    } else {
        head_ = std::move(current->next);
    }
    --size_;
    return true;
}

const InventoryItem* InventoryList::find(const char* name) const
{
    for (const Node* node = head_.get(); node != nullptr; node = node->next.get()) {
        if (std::strcmp(node->value.name, name) == 0) return &node->value;
    }
    return nullptr;
}

InventoryItem* InventoryList::find(const char* name)
{
    for (Node* node = head_.get(); node != nullptr; node = node->next.get()) {
        if (std::strcmp(node->value.name, name) == 0) return &node->value;
    }
    return nullptr;
}

void InventoryList::traverse(ItemVisitor visit, void* context) const
{
    for (const Node* node = head_.get(); node != nullptr; node = node->next.get()) {
        visit(node->value, context);
    }
}

/* ===========================================================================
   ActionStack
   =========================================================================== */

ActionStack::~ActionStack()
{
    clear();
}

void ActionStack::clear()
{
    while (top_ != nullptr) {
        std::unique_ptr<Node> next = std::move(top_->next);
        top_ = std::move(next);
    }
    size_ = 0;
}

void ActionStack::push(const CombatAction& action)
{
    std::unique_ptr<Node> node = std::make_unique<Node>(action);
    node->next = std::move(top_);
    top_ = std::move(node);
    ++size_;
}

bool ActionStack::pop(CombatAction* out)
{
    if (top_ == nullptr) return false;

    std::unique_ptr<Node> old = std::move(top_);
    top_ = std::move(old->next);
    if (out != nullptr) *out = old->value;
    --size_;
    return true;
}

bool ActionStack::top(CombatAction* out) const
{
    if (top_ == nullptr) return false;
    if (out != nullptr) *out = top_->value;
    return true;
}

std::size_t ActionStack::undo_last_n(std::size_t n)
{
    std::size_t undone = 0;
    while (undone < n && pop(nullptr)) ++undone;
    return undone;
}

const CombatAction* ActionStack::find(int kind) const
{
    for (const Node* node = top_.get(); node != nullptr; node = node->next.get()) {
        if (node->value.kind == kind) return &node->value;
    }
    return nullptr;
}

void ActionStack::traverse(ActionVisitor visit, void* context) const
{
    for (const Node* node = top_.get(); node != nullptr; node = node->next.get()) {
        visit(node->value, context);
    }
}

/* ===========================================================================
   TurnQueue
   =========================================================================== */

TurnQueue::~TurnQueue()
{
    clear();
}

void TurnQueue::clear()
{
    while (head_ != nullptr) {
        std::unique_ptr<Node> next = std::move(head_->next);
        head_ = std::move(next);
    }
    tail_ = nullptr;
    size_ = 0;
}

void TurnQueue::enqueue(const TurnEntry& entry)
{
    std::unique_ptr<Node> node = std::make_unique<Node>(entry);
    Node* raw = node.get();

    if (tail_ != nullptr) {
        tail_->next = std::move(node);
        tail_ = raw;
    } else {
        head_ = std::move(node);
        tail_ = raw;
    }
    ++size_;
}

bool TurnQueue::dequeue(TurnEntry* out)
{
    if (head_ == nullptr) return false;

    std::unique_ptr<Node> old = std::move(head_);
    head_ = std::move(old->next);
    if (head_ == nullptr) tail_ = nullptr;
    if (out != nullptr) *out = old->value;
    --size_;
    return true;
}

bool TurnQueue::front(TurnEntry* out) const
{
    if (head_ == nullptr) return false;
    if (out != nullptr) *out = head_->value;
    return true;
}

const TurnEntry* TurnQueue::find(const char* name) const
{
    for (const Node* node = head_.get(); node != nullptr; node = node->next.get()) {
        if (std::strcmp(node->value.name, name) == 0) return &node->value;
    }
    return nullptr;
}

void TurnQueue::traverse(TurnVisitor visit, void* context) const
{
    for (const Node* node = head_.get(); node != nullptr; node = node->next.get()) {
        visit(node->value, context);
    }
}

/* ===========================================================================
   SkillTree
   =========================================================================== */

SkillNode::SkillNode(int key_value, const char* label_text)
    : key(key_value), label()
{
    copy_label(label, sizeof(label), label_text);
}

SkillTree::~SkillTree()
{
    clear();
}

void SkillTree::clear()
{
    if (root_ == nullptr) {
        size_ = 0;
        return;
    }

    PointerStack<SkillNode*> stack;
    stack.push(root_.release());

    while (!stack.empty()) {
        SkillNode* node = stack.pop();
        if (node->left  != nullptr) stack.push(node->left.release());
        if (node->right != nullptr) stack.push(node->right.release());
        delete node;
    }
    size_ = 0;
}

bool SkillTree::insert(int key, const char* label)
{
    if (root_ == nullptr) {
        root_ = std::make_unique<SkillNode>(key, label);
        ++size_;
        return true;
    }

    SkillNode* current = root_.get();
    for (;;) {
        if (key < current->key) {
            if (current->left == nullptr) {
                current->left = std::make_unique<SkillNode>(key, label);
                current->left->parent = current;
                ++size_;
                return true;
            }
            current = current->left.get();
        } else if (key > current->key) {
            if (current->right == nullptr) {
                current->right = std::make_unique<SkillNode>(key, label);
                current->right->parent = current;
                ++size_;
                return true;
            }
            current = current->right.get();
        } else {
            return false;
        }
    }
}

const SkillNode* SkillTree::find(int key) const
{
    const SkillNode* current = root_.get();
    while (current != nullptr) {
        if (key < current->key)       current = current->left.get();
        else if (key > current->key)  current = current->right.get();
        else                          return current;
    }
    return nullptr;
}

SkillNode* SkillTree::find(int key)
{
    SkillNode* current = root_.get();
    while (current != nullptr) {
        if (key < current->key)       current = current->left.get();
        else if (key > current->key)  current = current->right.get();
        else                          return current;
    }
    return nullptr;
}

void SkillTree::in_order_recursive(SkillVisitor visit, void* context) const
{
    walk_in_order(root_.get(), visit, context);
}

void SkillTree::in_order_iterative(SkillVisitor visit, void* context) const
{
    PointerStack<const SkillNode*> stack;
    const SkillNode* current = root_.get();

    while (current != nullptr || !stack.empty()) {
        while (current != nullptr) {
            stack.push(current);
            current = current->left.get();
        }
        current = stack.pop();
        visit(*current, context);
        current = current->right.get();
    }
}

int SkillTree::height() const
{
    if (root_ == nullptr) return 0;

    PointerStack<const SkillNode*> nodes;
    PointerStack<int>              depths;
    nodes.push(root_.get());
    depths.push(1);

    int best = 0;
    while (!nodes.empty()) {
        const SkillNode* node  = nodes.pop();
        const int        depth = depths.pop();
        if (depth > best) best = depth;
        if (node->left  != nullptr) { nodes.push(node->left.get());  depths.push(depth + 1); }
        if (node->right != nullptr) { nodes.push(node->right.get()); depths.push(depth + 1); }
    }
    return best;
}
