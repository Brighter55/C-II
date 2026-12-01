// ===========================================================================
//  IS 267 — Concept Lab 6:  Two Traversals, One Tree
//
//  two_traversals.h -- the supplied interface. Read it; do not edit it.
//
//  The tree is a bestiary indexed by threat rating: a binary search tree
//  whose key is Monster::threat, so an in-order walk prints the bestiary
//  from least to most dangerous. That is the same listing print_bestiary()
//  produces in the engine, which is why Build 6 wants it.
//
//  You implement the in-order walk TWICE -- once recursively, once with an
//  explicit stack you wrote yourself -- and you measure what each one costs.
// ===========================================================================
#ifndef DD_LAB06_TWO_TRAVERSALS_H
#define DD_LAB06_TWO_TRAVERSALS_H

#include <string>

// ---------------------------------------------------------------------------
//  The node. Same field style as Monster in include/dungeon_delve.h: a fixed
//  char array for the species, ints for the numbers, raw child pointers.
// ---------------------------------------------------------------------------
struct BestiaryNode {
    char          species[24];
    int           threat;
    BestiaryNode* left;
    BestiaryNode* right;
};

// ---------------------------------------------------------------------------
//  Trail -- the output sink. SUPPLIED.
//
//  Both traversals write through this and nowhere else. That is what makes
//  "byte-identical output" a thing a test can check: the two walks produce
//  two std::strings and the test compares them with ==. Do not print from
//  inside a traversal; visit the node and let the Trail do the formatting,
//  or the two outputs will differ in whitespace and you will spend an hour
//  on it.
// ---------------------------------------------------------------------------
class Trail {
public:
    void visit(const BestiaryNode* node);        // appends "species(threat) "
    const std::string& text()  const { return text_; }
    int                count() const { return count_; }
    void clear();

private:
    std::string text_;
    int         count_ = 0;
};

// ---------------------------------------------------------------------------
//  DepthMeter -- the recursion's instrumentation. SUPPLIED.
//
//  This is how the stack depth of the recursive version gets MEASURED rather
//  than estimated. Thread it through the recursion: enter() on the way into
//  a frame that has a node in it, leave() on the way out. peak is the
//  high-water mark over the whole walk.
//
//  THE CONTRACT: a frame counts only when it actually holds a node. Call
//  enter() AFTER the null check, not before. That makes peak 0 on the empty
//  tree and 1 on the single-node tree, which is what the tests expect, and
//  it makes peak equal to the height of the tree, which is the number the
//  recommendation in ANALYSIS.md turns on.
// ---------------------------------------------------------------------------
struct DepthMeter {
    int current = 0;
    int peak    = 0;

    void enter() { ++current; if (current > peak) peak = current; }
    void leave() { --current; }
    void reset() { current = 0; peak = 0; }
};

// ---------------------------------------------------------------------------
//  NodeStack -- YOUR stack. You implement push() and pop() in traversals.cpp.
//
//  The iterative traversal may not use std::stack, std::vector, std::deque,
//  std::array, or any other standard-library container. Writing the stack is
//  the Week 6 skill; borrowing one skips it. traversals.cpp has a compile
//  guard that trips if <stack> gets included, and README.md says why.
//
//  The accessors are supplied on purpose. depth() and peak_depth() are the
//  numbers you report in ANALYSIS.md, so they are given to you already
//  correct -- which means the only way to get a wrong number is to fail to
//  maintain count_ and peak_ in push() and pop(). Maintain them.
// ---------------------------------------------------------------------------
class NodeStack {
public:
    // A fixed bound, chosen by you rather than by the operating system. That
    // is half the argument you are going to make in ANALYSIS.md: when this
    // stack runs out it says so and returns false, which is not what the
    // call stack does when it runs out.
    static constexpr int capacity = 64;

    // TODO (traversals.cpp): push `node` and keep count_ and peak_ honest.
    bool push(const BestiaryNode* node);

    // TODO (traversals.cpp): pop and return the top, or nullptr if empty.
    const BestiaryNode* pop();

    // SUPPLIED. These are the measurement. Do not change them.
    bool empty()      const { return count_ == 0; }
    bool full()       const { return count_ == capacity; }
    int  depth()      const { return count_; }      // entries right now
    int  peak_depth() const { return peak_; }       // most it ever held
    void reset()            { count_ = 0; peak_ = 0; }

private:
    const BestiaryNode* slots_[capacity] = {};
    int                 count_ = 0;
    int                 peak_  = 0;
};

// ---------------------------------------------------------------------------
//  The two traversals. YOURS, in traversals.cpp.
//
//  Both walk `root` in order and visit every node exactly once, through
//  `trail`. On the same tree they must produce byte-identical Trail text and
//  the same count -- on all five supplied trees, the empty one and the
//  single-node one included.
// ---------------------------------------------------------------------------
void traverse_recursive(const BestiaryNode* root, Trail& trail, DepthMeter& meter);
void traverse_iterative(const BestiaryNode* root, Trail& trail, NodeStack& stack);

// ---------------------------------------------------------------------------
//  The supplied trees, and the supplied answers. All in bestiary_tree.cpp.
//
//  Every tree is built by real BST insertion into an initially empty tree,
//  so "degenerate" here means what it means in the textbook: the keys went
//  in already sorted and the tree never got a chance to branch.
// ---------------------------------------------------------------------------
BestiaryNode* build_empty_tree();        // nullptr. Not a special case: a tree.
BestiaryNode* build_single_tree();       // one node
BestiaryNode* build_balanced_tree();     // 15 nodes, perfectly balanced, height 4
BestiaryNode* build_degenerate_tree();   // 12 nodes, ASCENDING inserts  -> right spine
BestiaryNode* build_descending_tree();   // 12 nodes, DESCENDING inserts -> left spine

void destroy_tree(BestiaryNode* root);   // SUPPLIED. Sanitizers are on; use it.
int  tree_height(const BestiaryNode* root);  // SUPPLIED, for cross-checking.

struct TreeCase {
    const char*     name;
    BestiaryNode* (*build)();
    int             node_count;
    int             height;             // == the recursive peak depth
    const char*     expected_in_order;  // the answer, supplied independently
                                        // of your code on purpose
    const char*     note;
};

extern const TreeCase TREE_CASES[];
extern const int      TREE_CASE_COUNT;

#endif // DD_LAB06_TWO_TRAVERSALS_H
