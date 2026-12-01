/* ===========================================================================
   IS 267 — Concept Lab 6:  Two Traversals, One Tree

   tests.cpp -- the supplied tests. These are the acceptance criteria from
   the assignment page, written down as code.

   Every one of them FAILS on the scaffold as shipped. All of them must PASS
   before you submit.

   Run them with:
       ./build/course-debug/two_traversals_tests

   You should not need to change this file. If you think a test is wrong,
   say so in ANALYSIS.md and bring it to the discussion -- do not quietly
   edit the test until it agrees with your code.
   =========================================================================== */

#include <cstdio>
#include <cstring>
#include <string>

#include "two_traversals.h"

/* ---- a very small test harness ------------------------------------------ */

static int g_failures = 0;

static void check(bool condition, const char* what)
{
    if (condition) {
        std::printf("  ok    %s\n", what);
    } else {
        std::printf("  FAIL  %s\n", what);
        g_failures++;
    }
}

static void checkf(bool condition, const char* what, const char* detail)
{
    if (condition) {
        std::printf("  ok    %s\n", what);
    } else {
        std::printf("  FAIL  %s\n", what);
        std::printf("        (%s)\n", detail);
        g_failures++;
    }
}

/* Per-tree variant: prefixes the tree's name so a failure says which tree. */
static void checkt(bool condition, const char* tree, const char* what,
                   const char* detail = nullptr)
{
    char label[128];
    std::snprintf(label, sizeof(label), "%-11s %s", tree, what);
    if (detail != nullptr) checkf(condition, label, detail);
    else                   check(condition, label);
}

static void group(const char* label)
{
    std::printf("\n%s\n", label);
}

/* What one tree's two walks produced. */
struct Walk {
    std::string recursive_text;
    std::string iterative_text;
    int         recursive_count;
    int         iterative_count;
    int         recursive_peak;
    int         iterative_peak;
};

static Walk walk(const TreeCase& tc)
{
    BestiaryNode* root = tc.build();

    Trail      rt;
    DepthMeter meter;
    traverse_recursive(root, rt, meter);

    Trail     it;
    NodeStack stack;
    traverse_iterative(root, it, stack);

    Walk w;
    w.recursive_text  = rt.text();
    w.iterative_text  = it.text();
    w.recursive_count = rt.count();
    w.iterative_count = it.count();
    w.recursive_peak  = meter.peak;
    w.iterative_peak  = stack.peak_depth();

    destroy_tree(root);
    return w;
}

static const TreeCase& case_named(const char* name)
{
    for (int i = 0; i < TREE_CASE_COUNT; i++)
        if (std::strcmp(TREE_CASES[i].name, name) == 0) return TREE_CASES[i];
    /* bestiary_tree.cpp is supplied and this cannot happen. */
    std::printf("  FATAL no tree case named %s\n", name);
    return TREE_CASES[0];
}

/* =========================================================================
   TEST 1 -- your stack works, before anything is built on it

   A broken NodeStack produces a wrong traversal that reads as a traversal
   bug, and you will spend the evening in the wrong function. So the stack
   gets tested on its own, first.
   ========================================================================= */
static void test_node_stack(void)
{
    group("NodeStack -- your stack, before anything is built on it");

    BestiaryNode a{}, b{}, c{};
    a.threat = 1; b.threat = 2; c.threat = 3;

    NodeStack s;
    check(s.empty(),           "a new stack is empty");
    check(s.depth() == 0,      "a new stack has depth 0");
    check(s.peak_depth() == 0, "a new stack has peak depth 0");
    check(s.pop() == nullptr,  "pop on an empty stack returns nullptr");

    check(s.push(&a), "push returns true");
    check(s.push(&b), "push again");
    check(s.push(&c), "push a third");
    check(!s.empty(),      "a stack with entries is not empty");
    check(s.depth() == 3,  "depth is 3 after three pushes");
    check(s.peak_depth() == 3, "peak depth is 3 after three pushes");

    check(s.pop() == &c, "pop returns the LAST pushed node");
    check(s.pop() == &b, "pop returns them in reverse order");
    check(s.depth() == 1, "depth drops as you pop");
    checkf(s.peak_depth() == 3,
           "peak depth stays at 3 after popping -- it is a high-water mark",
           "peak_depth() must not fall when you pop");

    check(s.pop() == &a,       "pop the last one");
    check(s.empty(),           "empty again");
    check(s.pop() == nullptr,  "pop past empty returns nullptr");
    check(s.peak_depth() == 3, "peak depth still records the deepest it got");

    check(!s.push(nullptr), "push(nullptr) is refused");

    NodeStack full;
    bool all_ok = true;
    for (int i = 0; i < NodeStack::capacity; i++)
        if (!full.push(&a)) all_ok = false;
    check(all_ok, "the stack accepts exactly `capacity` pushes");
    check(full.full(), "it reports full() at capacity");
    check(!full.push(&a), "a push past capacity returns false, it does not crash");
    check(full.depth() == NodeStack::capacity, "a refused push did not grow it");
}

/* =========================================================================
   TEST 2 -- byte-identical output on every supplied tree, empty one included

   Both walks are compared against each other AND against the expected text
   from bestiary_tree.cpp. Two traversals wrong in the same way agree with
   each other and still fail here, which is why that text is supplied
   separately from anybody's traversal.
   ========================================================================= */
static void test_identical_output(void)
{
    group("both traversals -- byte-identical, on all five trees");

    for (int i = 0; i < TREE_CASE_COUNT; i++) {
        const TreeCase& tc = TREE_CASES[i];
        const Walk w = walk(tc);

        checkt(w.recursive_text == tc.expected_in_order, tc.name,
               "recursive output is correct",
               w.recursive_text.empty() ? "produced nothing"
                                        : w.recursive_text.c_str());

        checkt(w.iterative_text == tc.expected_in_order, tc.name,
               "iterative output is correct",
               w.iterative_text.empty() ? "produced nothing"
                                        : w.iterative_text.c_str());

        checkt(w.recursive_text == w.iterative_text, tc.name,
               "the two outputs are byte-identical");

        checkt(w.recursive_count == tc.node_count &&
               w.iterative_count == tc.node_count, tc.name,
               "both visited every node exactly once");
    }
}

/* =========================================================================
   TEST 3 -- the recursion's depth is measured, and correct

   An in-order recursion that returns on null BEFORE counting the frame
   reaches exactly the height of the tree, and the heights in TREE_CASES are
   cross-checked against tree_height() here. A peak of 0 on a non-empty tree
   means the DepthMeter was never threaded through: the traversal can be
   correct and the measurement still missing, and the measurement is half
   the lab.
   ========================================================================= */
static void test_recursive_depth_measured(void)
{
    group("recursion -- the DepthMeter is threaded through and reads right");

    for (int i = 0; i < TREE_CASE_COUNT; i++) {
        const TreeCase& tc = TREE_CASES[i];

        BestiaryNode* root = tc.build();
        const int actual_height = tree_height(root);
        destroy_tree(root);
        checkt(actual_height == tc.height, tc.name,
               "TREE_CASES height agrees with tree_height()");

        const Walk w = walk(tc);
        char what[64], detail[64];
        std::snprintf(what, sizeof(what), "recursive peak depth is %d", tc.height);
        std::snprintf(detail, sizeof(detail), "measured %d, expected %d",
                      w.recursive_peak, tc.height);
        checkt(w.recursive_peak == tc.height, tc.name, what, detail);
    }
}

/* =========================================================================
   TEST 4 -- the explicit stack's depth is measured

   The iterative peak is read off YOUR stack's high-water mark. The exact
   value depends on which correct algorithm you wrote, so this does not pin
   it to one number. What it pins: 0 on the empty tree, non-zero on every
   other tree, never more than the node count.
   ========================================================================= */
static void test_iterative_depth_measured(void)
{
    group("iteration -- the stack's high-water mark is real");

    for (int i = 0; i < TREE_CASE_COUNT; i++) {
        const TreeCase& tc = TREE_CASES[i];
        const Walk w = walk(tc);

        char what[64], detail[64];
        std::snprintf(detail, sizeof(detail), "measured %d", w.iterative_peak);

        if (tc.node_count == 0) {
            checkt(w.iterative_peak == 0, tc.name,
                   "iterative peak depth is 0 (nothing to push)", detail);
            continue;
        }

        checkt(w.iterative_peak > 0, tc.name,
               "iterative peak depth was measured (> 0)",
               "peak_depth() returned 0 -- push() is not maintaining peak_");

        std::snprintf(what, sizeof(what),
                      "iterative peak depth is at most %d", tc.node_count);
        checkt(w.iterative_peak <= tc.node_count, tc.name, what, detail);
    }
}

/* =========================================================================
   TEST 5 -- the finding, and the flip. Read this one twice.

   On the DEGENERATE tree -- ascending inserts, a right spine -- the
   recursion goes twelve frames deep while the explicit stack barely fills,
   because every left child is null and gets popped immediately. On the
   DESCENDING tree -- a left spine, same twelve nodes, same height,
   byte-identical output -- the stack must hold the whole spine before it
   can visit anything.

   Same nodes, same height, same output, different cost. That is the shape
   at which the answer flips, and ANALYSIS.md has to name it.
   ========================================================================= */
static void test_the_flip(void)
{
    group("the finding -- where the cheaper traversal stops being cheaper");

    const Walk deg = walk(case_named("degenerate"));
    const Walk des = walk(case_named("descending"));

    check(deg.recursive_text == des.recursive_text,
          "the two spines produce byte-identical output");
    check(deg.recursive_peak == des.recursive_peak,
          "the recursion costs the same on both spines (height is the same)");

    char detail[128];
    std::snprintf(detail, sizeof(detail),
                  "degenerate: recursive %d, iterative %d",
                  deg.recursive_peak, deg.iterative_peak);
    checkf(deg.iterative_peak < deg.recursive_peak,
           "on the RIGHT spine the explicit stack stays shallower than the recursion",
           detail);

    std::snprintf(detail, sizeof(detail),
                  "right spine: %d, left spine: %d",
                  deg.iterative_peak, des.iterative_peak);
    checkf(des.iterative_peak > deg.iterative_peak,
           "on the LEFT spine the explicit stack goes deeper than on the right",
           detail);
}

int main()
{
    std::printf("IS 267 Concept Lab 6 tests -- Two Traversals, One Tree\n");
    std::printf("%d supplied trees.\n", TREE_CASE_COUNT);

    test_node_stack();
    test_identical_output();
    test_recursive_depth_measured();
    test_iterative_depth_measured();
    test_the_flip();

    std::printf("\n=======================================\n");
    if (g_failures == 0) {
        std::printf("All checks passed.\n");
    } else {
        std::printf("%d check(s) FAILED.\n", g_failures);
    }
    std::printf("=======================================\n");
    return g_failures == 0 ? 0 : 1;
}
