// ===========================================================================
//  IS 267 — Concept Lab 6:  Two Traversals, One Tree
//
//  two_traversals.cpp -- the driver. You do not have to edit this file.
//
//  It runs both traversals over all five supplied trees, compares their
//  output byte for byte, and prints the MEASURED stack depth each one
//  reached. The numbers it prints are the numbers you copy into
//  ANALYSIS.md -- there is nothing to estimate anywhere in this lab.
//
//  Build and run, from the top of the repository:
//      cmake --preset course-debug
//      cmake --build --preset course-debug
//      ./build/course-debug/two_traversals
//      ./build/course-debug/two_traversals_tests
// ===========================================================================
#include <cstdio>
#include <cstring>

#include "two_traversals.h"

namespace {

struct Result {
    bool matched;
    int  recursive_peak;
    int  iterative_peak;
    int  visited;
};

Result run_one(const TreeCase& tc)
{
    BestiaryNode* root = tc.build();

    Trail      rec_trail;
    DepthMeter meter;
    traverse_recursive(root, rec_trail, meter);

    Trail     itr_trail;
    NodeStack stack;
    traverse_iterative(root, itr_trail, stack);

    std::printf("\n--- %s (%d nodes, height %d) ---\n",
                tc.name, tc.node_count, tc.height);
    std::printf("  %s\n", tc.note);
    std::printf("  recursive : \"%s\"\n", rec_trail.text().c_str());
    std::printf("  iterative : \"%s\"\n", itr_trail.text().c_str());
    std::printf("  expected  : \"%s\"\n", tc.expected_in_order);

    const bool same_as_each_other = (rec_trail.text() == itr_trail.text());
    const bool same_as_expected   = (rec_trail.text() == tc.expected_in_order);

    std::printf("  byte-identical to each other : %s\n",
                same_as_each_other ? "yes" : "NO");
    std::printf("  byte-identical to expected   : %s\n",
                same_as_expected ? "yes" : "NO");
    std::printf("  MEASURED max depth  recursive: %-3d  iterative: %-3d\n",
                meter.peak, stack.peak_depth());

    destroy_tree(root);

    Result r;
    r.matched        = same_as_each_other && same_as_expected;
    r.recursive_peak = meter.peak;
    r.iterative_peak = stack.peak_depth();
    r.visited        = rec_trail.count();
    return r;
}

} // namespace

int main()
{
    std::printf("IS 267 Concept Lab 6 - Two Traversals, One Tree\n");
    std::printf("Five trees. Two walks. One of them is cheaper, and it "
                "depends on the shape.\n");

    Result results[8];
    int n = TREE_CASE_COUNT;
    if (n > 8) n = 8;

    for (int i = 0; i < n; i++)
        results[i] = run_one(TREE_CASES[i]);

    // ---- the table you copy into ANALYSIS.md ------------------------------
    std::printf("\n=======================================================\n");
    std::printf("MEASURED STACK DEPTH\n");
    std::printf("=======================================================\n");
    std::printf("  %-12s %7s %10s %10s %8s\n",
                "tree", "nodes", "recursive", "iterative", "output");
    for (int i = 0; i < n; i++) {
        std::printf("  %-12s %7d %10d %10d %8s\n",
                    TREE_CASES[i].name,
                    TREE_CASES[i].node_count,
                    results[i].recursive_peak,
                    results[i].iterative_peak,
                    results[i].matched ? "ok" : "MISMATCH");
    }

    // ---- the comparison the recommendation turns on -----------------------
    const TreeCase* deg = nullptr;
    const TreeCase* des = nullptr;
    const Result*   deg_r = nullptr;
    const Result*   des_r = nullptr;
    for (int i = 0; i < n; i++) {
        if (std::strcmp(TREE_CASES[i].name, "degenerate") == 0) {
            deg = &TREE_CASES[i]; deg_r = &results[i];
        } else if (std::strcmp(TREE_CASES[i].name, "descending") == 0) {
            des = &TREE_CASES[i]; des_r = &results[i];
        }
    }

    if (deg != nullptr && des != nullptr) {
        std::printf("\n-------------------------------------------------------\n");
        std::printf("THE TWO SPINES -- same nodes, same height, same output\n");
        std::printf("-------------------------------------------------------\n");
        std::printf("  %-12s recursive %3d   iterative %3d\n",
                    deg->name, deg_r->recursive_peak, deg_r->iterative_peak);
        std::printf("  %-12s recursive %3d   iterative %3d\n",
                    des->name, des_r->recursive_peak, des_r->iterative_peak);
        std::printf("\n  Those four numbers are the whole argument. Do not\n"
                    "  write the recommendation until you can say why the\n"
                    "  iterative column is not the same in both rows.\n");
    }

    std::printf("\nNow run the tests, then write ANALYSIS.md.\n");
    std::printf("Copy the measured numbers. Do not estimate any of them.\n");
}
