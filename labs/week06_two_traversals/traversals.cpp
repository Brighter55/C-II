/* ===========================================================================
   IS 267 — Concept Lab 6:  Two Traversals, One Tree

   traversals.cpp -- YOUR FILE. Four TODOs, all of them in here.

   Order to work in:
       1. NodeStack::push and NodeStack::pop
       2. traverse_recursive
       3. traverse_iterative

   Do 1 before 3. The iterative traversal is not debuggable on top of a
   stack you have not tested, and the depth number it reports is only worth
   reading if push() is maintaining peak_.
   =========================================================================== */

#include "two_traversals.h"

/* ---------------------------------------------------------------------------
   THE RULE FOR THIS FILE, enforced below.

   The iterative traversal uses YOUR stack. No std::stack, no std::vector, no
   std::deque, no std::array, no std::list -- in this file, at all. Writing
   the explicit stack is the Week 6 skill; including <stack> is a way of not
   learning it, and it also destroys the measurement, because std::stack has
   no high-water mark and will not tell you how deep it went.

   The guards below catch the common cases. They are not a security measure
   and you could obviously get around them; do not. README.md says why.

   (If one of these fires on a compiler the course does not grade with, and
   you have not included any of these headers, delete the guard that fired
   and keep the rule. The rule is the assignment; the guard is a convenience.)
   --------------------------------------------------------------------------- */
#if defined(_GLIBCXX_STACK) || defined(_LIBCPP_STACK) || defined(_STACK_)
#error "Concept Lab 6: the iterative traversal must use your own NodeStack, not std::stack. Remove the #include <stack>."
#endif
#if defined(_GLIBCXX_VECTOR) || defined(_LIBCPP_VECTOR) || defined(_VECTOR_)
#error "Concept Lab 6: no std::vector in this file -- NodeStack is the stack. Remove the #include <vector>."
#endif
#if defined(_GLIBCXX_DEQUE)  || defined(_LIBCPP_DEQUE) || \
    defined(_GLIBCXX_LIST)   || defined(_LIBCPP_LIST)  || \
    defined(_GLIBCXX_ARRAY)  || defined(_LIBCPP_ARRAY)
#error "Concept Lab 6: no standard-library container in this file. Use NodeStack."
#endif

/* ===========================================================================
   TODO 1 -- NodeStack::push

   Store `node` in the next free slot and grow the stack by one.

   Return false and change nothing if the stack is already full (capacity is
   NodeStack::capacity) or if `node` is null.

   KEEP THE MEASUREMENT HONEST. After you increment count_, do exactly this:

       if (count_ > peak_) peak_ = count_;

   peak_ is the number you will report in ANALYSIS.md as the measured maximum
   stack depth of the iterative traversal. It is a measurement if and only if
   this line is here. Without it peak_depth() returns 0 forever and the
   number in your report is a guess with a straight face on it.
   =========================================================================== */
bool NodeStack::push(const BestiaryNode* node)
{
    if (node == nullptr || count_ == capacity) return false;
    slots_[count_++] = node;
    if (count_ > peak_) peak_ = count_;
    return true;
}

/* ===========================================================================
   TODO 2 -- NodeStack::pop

   Shrink the stack by one and return the node that was on top. Return
   nullptr if the stack is empty.

   Do NOT touch peak_ here. peak_ is a high-water mark: it records the
   deepest the stack ever got, not how deep it is now. Lowering it on a pop
   would turn the measurement into "how deep was it at the end", which is
   zero for every traversal that finishes, which is useless.
   =========================================================================== */
const BestiaryNode* NodeStack::pop()
{
    if (count_ == 0) return nullptr;
    return slots_[--count_];
}

/* ===========================================================================
   TODO 3 -- traverse_recursive

   In-order: the whole left subtree, then this node, then the whole right
   subtree. Visit a node by calling trail.visit(node) -- never by printing.

   Thread the DepthMeter through so the depth is measured:

       - return immediately on a null node, BEFORE touching the meter
       - meter.enter() once you know you have a real node
       - meter.leave() on the way out of that same frame, on every path

   Get the order of those two right. enter() before the null check counts
   the null children too and reports a peak one larger than the height;
   forgetting leave() makes `current` climb forever and the peak meaningless.
   The tests check the exact peak on all five trees, so both mistakes show up.

   An empty tree is not a special case to be handled before you start. It is
   the base case. If you find yourself writing `if (root == nullptr)` twice,
   once outside and once inside, you have written the special case.
   =========================================================================== */
void traverse_recursive(const BestiaryNode* root, Trail& trail, DepthMeter& meter)
{
    if (root == nullptr) return;
    meter.enter();
    traverse_recursive(root->left, trail, meter);
    trail.visit(root);
    traverse_recursive(root->right, trail, meter);
    meter.leave();
}

/* ===========================================================================
   TODO 4 -- traverse_iterative

   The same in-order walk, the same Trail text, byte for byte, with no
   recursion anywhere -- not in this function, not in a helper it calls.

   The shape of it, in words, so that you are implementing an algorithm and
   not guessing at one:

       start with a cursor at the root
       while the cursor is a real node, or the stack is not empty:
           walk the cursor as far left as it goes, pushing each node you
               pass on the way down
           pop a node; that is the next one in order; visit it
           move the cursor to that node's right child

   The stack is the parameter you were handed. It arrives empty; do not
   create another one, and do not reset it -- the caller reads peak_depth()
   off it after you return, and that number is the deliverable.

   The loop condition matters. "while not stack.empty()" alone exits before
   it starts on a non-empty tree, because nothing has been pushed yet.
   =========================================================================== */
void traverse_iterative(const BestiaryNode* root, Trail& trail, NodeStack& stack)
{
    const BestiaryNode* cursor = root;
    while (cursor != nullptr || !stack.empty()) {
        while (cursor != nullptr) {
            stack.push(cursor);
            cursor = cursor->left;
        }
        cursor = stack.pop();
        trail.visit(cursor);
        cursor = cursor->right;
    }
}
