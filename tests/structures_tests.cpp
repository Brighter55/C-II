/* ===========================================================================
   structures_tests.cpp -- Build 6 acceptance checks.

   These are the behaviour the four hand-written structures must keep:
   order, ownership, and teardown. The large-size cases at the end exist to
   prove the destructors are iterative; a recursive teardown overflows the
   call stack long before a hundred thousand nodes.
   =========================================================================== */

#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

#include "structures.h"

static int g_failures = 0;

static void check(bool condition, const char* what)
{
    if (condition) {
        std::printf("  ok    %s\n", what);
    } else {
        std::printf("  FAIL  %s\n", what);
        ++g_failures;
    }
}

static void group(const char* label)
{
    std::printf("\n%s\n", label);
}

static InventoryItem item(const char* name, int quantity, int value)
{
    InventoryItem out{};
    std::snprintf(out.name, sizeof(out.name), "%s", name);
    out.quantity = quantity;
    out.value    = value;
    return out;
}

static CombatAction action(int kind, const char* target, int amount)
{
    CombatAction out{};
    out.kind   = kind;
    out.amount = amount;
    std::snprintf(out.target, sizeof(out.target), "%s", target);
    return out;
}

static TurnEntry turn(const char* name, int initiative)
{
    TurnEntry out{};
    std::snprintf(out.name, sizeof(out.name), "%s", name);
    out.initiative = initiative;
    return out;
}

static void collect_item(const InventoryItem& value, void* context)
{
    static_cast<std::vector<std::string>*>(context)->push_back(value.name);
}

static void collect_turn(const TurnEntry& value, void* context)
{
    static_cast<std::vector<std::string>*>(context)->push_back(value.name);
}

static void collect_key(const SkillNode& value, void* context)
{
    static_cast<std::vector<int>*>(context)->push_back(value.key);
}

/* ------------------------------------------------------------------------- */

static void test_inventory_list()
{
    group("InventoryList -- singly linked, front insert, remove, find");

    InventoryList list;
    check(list.empty(), "a new list is empty");
    check(list.find("potion") == nullptr, "find on an empty list returns null");

    list.push_front(item("potion", 2, 10));
    list.push_front(item("rope",   1, 5));
    list.push_front(item("torch",  6, 1));
    check(list.size() == 3, "size is 3 after three pushes");

    check(list.find("rope") != nullptr, "find finds a middle item");
    check(list.find("rope")->quantity == 1, "the found item keeps its value");
    check(list.find("sword") == nullptr, "find for a missing name returns null");

    std::vector<std::string> order;
    list.traverse(collect_item, &order);
    check(order.size() == 3, "traverse visits every node");
    check(order[0] == "torch" && order[1] == "rope" && order[2] == "potion",
          "front insert means the newest item is visited first");

    check(list.remove("rope"), "remove finds and unlinks a middle item");
    check(list.size() == 2, "size drops after remove");
    check(list.find("rope") == nullptr, "the removed item is gone");

    check(list.remove("torch"), "remove can unlink the head");
    check(list.remove("potion"), "remove can unlink the tail");
    check(list.empty(), "the list is empty after removing everything");
    check(!list.remove("potion"), "remove on a missing name returns false");

    InventoryList big;
    for (int i = 0; i < 100000; ++i) {
        big.push_front(item("filler", i, i));
    }
    check(big.size() == 100000, "one hundred thousand nodes pushed");
    big.clear();
    check(big.empty(), "one hundred thousand nodes cleared without recursion");
}

static void test_action_stack()
{
    group("ActionStack -- LIFO, undo_last_n");

    ActionStack stack;
    CombatAction out{};
    check(!stack.pop(&out), "pop on an empty stack returns false");
    check(!stack.top(&out), "top on an empty stack returns false");

    stack.push(action(1, "goblin", 3));
    stack.push(action(2, "self",   0));
    stack.push(action(3, "potion", 1));
    check(stack.size() == 3, "size is 3 after three pushes");

    check(stack.top(&out) && out.kind == 3, "top returns the most recent action");
    check(stack.pop(&out) && out.kind == 3, "pop returns the most recent action first");
    check(stack.pop(&out) && out.kind == 2, "then the one before it");
    check(stack.pop(&out) && out.kind == 1, "then the oldest");
    check(stack.empty(), "the stack empties in LIFO order");
    check(!stack.pop(&out), "pop past empty returns false");

    stack.push(action(1, "a", 1));
    stack.push(action(1, "b", 2));
    stack.push(action(2, "c", 3));
    check(stack.find(2) != nullptr && stack.find(2)->amount == 3,
          "find returns the most recent action of that kind");

    check(stack.undo_last_n(2) == 2, "undo_last_n(2) undoes two actions");
    check(stack.size() == 1, "two actions remain undone");
    check(stack.undo_last_n(5) == 1, "undo_last_n past the end undoes what is left");
    check(stack.empty(), "undoing everything empties the stack");

    for (int i = 0; i < 100000; ++i) stack.push(action(1, "x", i));
    check(stack.size() == 100000, "one hundred thousand actions pushed");
    stack.clear();
    check(stack.empty(), "one hundred thousand actions cleared without recursion");
}

static void test_turn_queue()
{
    group("TurnQueue -- FIFO, tail pointer, find");

    TurnQueue queue;
    TurnEntry out{};
    check(!queue.dequeue(&out), "dequeue on an empty queue returns false");
    check(!queue.front(&out), "front on an empty queue returns false");

    queue.enqueue(turn("Ash", 20));
    queue.enqueue(turn("Goblin", 15));
    queue.enqueue(turn("Kobold", 10));
    check(queue.size() == 3, "size is 3 after three enqueues");

    check(queue.front(&out) && std::strcmp(out.name, "Ash") == 0,
          "front returns the first enqueued entry");
    check(queue.dequeue(&out) && std::strcmp(out.name, "Ash") == 0,
          "dequeue returns the first enqueued entry");
    check(queue.dequeue(&out) && std::strcmp(out.name, "Goblin") == 0,
          "then the second");
    check(queue.dequeue(&out) && std::strcmp(out.name, "Kobold") == 0,
          "then the third");
    check(queue.empty(), "the queue empties in FIFO order");

    queue.enqueue(turn("Ash", 20));
    check(queue.find("Ash") != nullptr, "find finds an entry by name");
    check(queue.find("Ogre") == nullptr, "find for a missing name returns null");

    std::vector<std::string> order;
    queue.enqueue(turn("Goblin", 15));
    queue.enqueue(turn("Kobold", 10));
    queue.traverse(collect_turn, &order);
    check(order.size() == 3 && order[0] == "Ash" && order[2] == "Kobold",
          "traverse walks from front to back");

    for (int i = 0; i < 100000; ++i) queue.enqueue(turn("filler", i));
    check(queue.size() == 100003, "one hundred thousand entries enqueued");
    queue.clear();
    check(queue.empty(), "one hundred thousand entries cleared without recursion");
}

static void test_skill_tree()
{
    group("SkillTree -- insert, find, two traversals, iterative teardown");

    SkillTree tree;
    check(tree.empty(), "a new tree is empty");
    check(tree.height() == 0, "an empty tree has height 0");
    check(tree.find(5) == nullptr, "find on an empty tree returns null");

    check(tree.insert(8, "warg"), "insert into an empty tree returns true");
    check(tree.size() == 1, "size is 1");
    check(tree.height() == 1, "a single node has height 1");
    check(tree.find(8) != nullptr && std::strcmp(tree.find(8)->label, "warg") == 0,
          "find returns the inserted node");
    check(!tree.insert(8, "duplicate"), "a duplicate key is refused");
    check(tree.size() == 1, "a refused duplicate does not change the size");

    const int keys[] = { 4, 12, 2, 6, 10, 14, 1, 3, 5, 7, 9, 11, 13, 15 };
    for (int key : keys) tree.insert(key, "skill");
    check(tree.size() == 15, "fifteen distinct keys inserted");
    check(tree.height() == 4, "median-first insertion gives height 4");

    std::vector<int> recursive_order;
    std::vector<int> iterative_order;
    tree.in_order_recursive(collect_key, &recursive_order);
    tree.in_order_iterative(collect_key, &iterative_order);
    check(recursive_order.size() == 15, "recursive traversal visits every node");
    check(recursive_order == iterative_order,
          "recursive and iterative traversals agree");
    bool sorted = true;
    for (std::size_t i = 1; i < recursive_order.size(); ++i) {
        if (recursive_order[i - 1] >= recursive_order[i]) sorted = false;
    }
    check(sorted, "in-order visits keys in ascending order");

    SkillTree empty;
    std::vector<int> nothing;
    empty.in_order_recursive(collect_key, &nothing);
    empty.in_order_iterative(collect_key, &nothing);
    check(nothing.empty(), "both traversals produce nothing on an empty tree");

    SkillTree right_spine;
    for (int i = 1; i <= 1000; ++i) right_spine.insert(i, "skill");
    check(right_spine.height() == 1000, "ascending inserts build a right spine");
    check(right_spine.find(1000) != nullptr, "find reaches the deepest key");
    check(right_spine.find(0) == nullptr, "find for a missing key returns null");

    std::vector<int> spine_recursive;
    std::vector<int> spine_iterative;
    right_spine.in_order_recursive(collect_key, &spine_recursive);
    right_spine.in_order_iterative(collect_key, &spine_iterative);
    check(spine_recursive == spine_iterative,
          "both traversals survive a thousand-node spine");
    check(spine_iterative.size() == 1000, "the spine traversal visits every node");

    SkillTree left_spine;
    for (int i = 1000; i >= 1; --i) left_spine.insert(i, "skill");
    check(left_spine.height() == 1000, "descending inserts build a left spine");

    /* A 20000-node spine is deep enough that a recursive unique_ptr teardown
       overflows the call stack, and a sorted build of it is cheap enough to
       run in a debug test. */
    SkillTree deep;
    for (int i = 1; i <= 20000; ++i) deep.insert(i, "skill");
    check(deep.height() == 20000, "a twenty-thousand-node spine has height 20000");
    deep.clear();
    check(deep.empty(), "the deep spine is cleared without recursion");

    /* A hundred thousand nodes of bushy shape check mass teardown and leaks
       without paying the spine's quadratic build cost. */
    SkillTree big;
    unsigned state = 12345u;
    for (int i = 0; i < 100000; ++i) {
        state = state * 1664525u + 1013904223u;
        big.insert(static_cast<int>(state % 200000u), "skill");
    }
    check(big.size() > 50000, "a hundred thousand random inserts filled the tree");
    big.clear();
    check(big.empty(), "one hundred thousand nodes cleared without recursion");
}

int main()
{
    std::printf("Build 6 -- structures by hand\n");

    test_inventory_list();
    test_action_stack();
    test_turn_queue();
    test_skill_tree();

    std::printf("\n=======================================\n");
    if (g_failures == 0) {
        std::printf("All checks passed.\n");
    } else {
        std::printf("%d check(s) FAILED.\n", g_failures);
    }
    std::printf("=======================================\n");
    return g_failures == 0 ? 0 : 1;
}
