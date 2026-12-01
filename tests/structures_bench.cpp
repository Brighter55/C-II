/* ===========================================================================
   structures_bench.cpp -- Build 6 measurements.

   Run this in the release preset. The numbers go into COMPLEXITY.md, and a
   debug build measures debug iterators and an unoptimized loop, not the
   structures.

   Each row is time per operation: a batch total divided by the number of
   operations it performed. Setup and teardown happen outside the timed
   region, and the data is prepared before the clock starts, so a row
   measures the structure rather than snprintf and the allocator's cleanup.

   Every figure is the median of five runs. The sorted-tree build is so
   expensive at the largest size that it is timed once.

   Build and run:
       cmake --preset course-release
       cmake --build --preset course-release --config Release
       ./build/course-release/Release/structures_bench
   =========================================================================== */

#include <algorithm>
#include <chrono>
#include <cstdio>
#include <random>
#include <string>
#include <vector>

#include "structures.h"

using Clock = std::chrono::steady_clock;

static volatile long long g_sink = 0;

static double elapsed_ms(Clock::time_point a, Clock::time_point b)
{
    return std::chrono::duration<double, std::milli>(b - a).count();
}

template <typename Reset, typename Fn>
static double median_ms(int runs, Reset reset, Fn body)
{
    std::vector<double> samples;
    samples.reserve(static_cast<std::size_t>(runs));
    for (int i = 0; i < runs; ++i) {
        reset();
        const Clock::time_point a = Clock::now();
        body();
        const Clock::time_point b = Clock::now();
        samples.push_back(elapsed_ms(a, b));
    }
    std::sort(samples.begin(), samples.end());
    return samples[samples.size() / 2];
}

template <typename Fn>
static double median_ms(int runs, Fn body)
{
    return median_ms(runs, [] {}, body);
}

static void make_name(char* buffer, std::size_t size, const char* prefix, int index)
{
    std::snprintf(buffer, size, "%s%d", prefix, index);
}

static void count_item(const InventoryItem&, void*)  { g_sink += 1; }
static void count_action(const CombatAction&, void*) { g_sink += 1; }
static void count_turn(const TurnEntry&, void*)      { g_sink += 1; }
static void count_skill(const SkillNode&, void*)     { g_sink += 1; }

/* ------------------------------------------------------------------------- */

enum BenchOp {
    OP_LIST_INSERT,
    OP_LIST_FIND,
    OP_LIST_REMOVE,
    OP_LIST_TRAVERSE,
    OP_STACK_PUSH,
    OP_STACK_POP,
    OP_STACK_FIND,
    OP_STACK_UNDO,
    OP_STACK_TRAVERSE,
    OP_QUEUE_ENQUEUE,
    OP_QUEUE_DEQUEUE,
    OP_QUEUE_FIND,
    OP_QUEUE_TRAVERSE,
    OP_TREE_INSERT,
    OP_TREE_FIND,
    OP_TREE_TRAVERSE,
    OP_TREE_INSERT_SORTED,
    OP_TREE_FIND_SORTED,
    OP_COUNT
};

static const char* const OP_NAMES[OP_COUNT] = {
    "InventoryList::insert",
    "InventoryList::find",
    "InventoryList::remove(miss)",
    "InventoryList::traverse",
    "ActionStack::push",
    "ActionStack::pop",
    "ActionStack::find(bottom)",
    "ActionStack::undo_last_n",
    "ActionStack::traverse",
    "TurnQueue::enqueue",
    "TurnQueue::dequeue",
    "TurnQueue::find(tail)",
    "TurnQueue::traverse",
    "SkillTree::insert",
    "SkillTree::find",
    "SkillTree::traverse",
    "SkillTree::insert*",
    "SkillTree::find*",
};

static const char* const OP_PREDICTED[OP_COUNT] = {
    "O(1)", "O(n)", "O(n)", "O(n)",
    "O(1)", "O(1)", "O(n)", "O(1) per undo", "O(n)",
    "O(1)", "O(1)", "O(n)", "O(n)",
    "O(log n)", "O(log n)", "O(n)", "O(n)", "O(n)",
};

struct SizeResult {
    double ms[OP_COUNT] = {};
};

static SizeResult measure_size(std::size_t n, const std::vector<int>& shuffled)
{
    SizeResult result;
    const int reps = static_cast<int>(std::max<std::size_t>(10, 2000000 / n));

    std::vector<InventoryItem> items(static_cast<std::size_t>(n));
    std::vector<CombatAction>  actions(static_cast<std::size_t>(n));
    std::vector<TurnEntry>     turns(static_cast<std::size_t>(n));
    for (std::size_t i = 0; i < n; ++i) {
        make_name(items[i].name, sizeof(items[i].name), "item", static_cast<int>(i));
        items[i].quantity = static_cast<int>(i) % 5 + 1;
        items[i].value    = static_cast<int>(i);

        actions[i].kind   = 1;
        actions[i].amount = static_cast<int>(i);
        make_name(actions[i].target, sizeof(actions[i].target), "t", static_cast<int>(i));

        make_name(turns[i].name, sizeof(turns[i].name), "turn", static_cast<int>(i));
        turns[i].initiative = static_cast<int>(i);
    }

    const char* const tail_item = items[0].name;    /* item 0 is the list's tail */
    char last_turn[32];
    make_name(last_turn, sizeof(last_turn), "turn", static_cast<int>(n) - 1);

    /* InventoryList ------------------------------------------------------- */
    {
        InventoryList list;
        result.ms[OP_LIST_INSERT] = median_ms(5,
            [&] { list.clear(); },
            [&] {
                for (const InventoryItem& value : items) list.push_front(value);
            }) / static_cast<double>(n);

        /* The last timed run leaves the list holding all n items. */

        result.ms[OP_LIST_FIND] = median_ms(5, [&] {
            for (int r = 0; r < reps; ++r) g_sink += list.find(tail_item) != nullptr;
        }) / reps;

        result.ms[OP_LIST_REMOVE] = median_ms(5, [&] {
            for (int r = 0; r < reps; ++r) g_sink += list.remove("missing") ? 1 : 0;
        }) / reps;

        result.ms[OP_LIST_TRAVERSE] = median_ms(5, [&] {
            list.traverse(count_item, nullptr);
        });
    }

    /* ActionStack --------------------------------------------------------- */
    {
        ActionStack stack;
        result.ms[OP_STACK_PUSH] = median_ms(5,
            [&] { stack.clear(); },
            [&] {
                for (const CombatAction& value : actions) stack.push(value);
            }) / static_cast<double>(n);

        result.ms[OP_STACK_POP] = median_ms(5,
            [&] {
                stack.clear();
                for (const CombatAction& value : actions) stack.push(value);
            },
            [&] {
                CombatAction out{};
                while (stack.pop(&out)) g_sink += out.amount;
            }) / static_cast<double>(n);

        /* A kind-2 action is pushed first, so finding it scans the whole
           stack. find() returns the most recent of that kind. */
        stack.clear();
        CombatAction buried = actions[0];
        buried.kind = 2;
        stack.push(buried);
        for (std::size_t i = 1; i < n; ++i) stack.push(actions[i]);

        result.ms[OP_STACK_FIND] = median_ms(5, [&] {
            for (int r = 0; r < reps; ++r) g_sink += stack.find(2) != nullptr;
        }) / reps;

        result.ms[OP_STACK_UNDO] = median_ms(5,
            [&] {
                stack.clear();
                for (const CombatAction& value : actions) stack.push(value);
            },
            [&] { g_sink += static_cast<long long>(stack.undo_last_n(n)); }
        ) / static_cast<double>(n);

        stack.clear();
        for (const CombatAction& value : actions) stack.push(value);
        result.ms[OP_STACK_TRAVERSE] = median_ms(5, [&] {
            stack.traverse(count_action, nullptr);
        });
    }

    /* TurnQueue ----------------------------------------------------------- */
    {
        TurnQueue queue;
        result.ms[OP_QUEUE_ENQUEUE] = median_ms(5,
            [&] { queue.clear(); },
            [&] {
                for (const TurnEntry& value : turns) queue.enqueue(value);
            }) / static_cast<double>(n);

        result.ms[OP_QUEUE_DEQUEUE] = median_ms(5,
            [&] {
                queue.clear();
                for (const TurnEntry& value : turns) queue.enqueue(value);
            },
            [&] {
                TurnEntry out{};
                while (queue.dequeue(&out)) g_sink += out.initiative;
            }) / static_cast<double>(n);

        queue.clear();
        for (const TurnEntry& value : turns) queue.enqueue(value);

        result.ms[OP_QUEUE_FIND] = median_ms(5, [&] {
            for (int r = 0; r < reps; ++r) g_sink += queue.find(last_turn) != nullptr;
        }) / reps;

        result.ms[OP_QUEUE_TRAVERSE] = median_ms(5, [&] {
            queue.traverse(count_turn, nullptr);
        });
    }

    /* SkillTree, shuffled ------------------------------------------------- */
    {
        SkillTree tree;
        result.ms[OP_TREE_INSERT] = median_ms(5,
            [&] { tree.clear(); },
            [&] {
                for (int key : shuffled) tree.insert(key, "skill");
            }) / static_cast<double>(n);

        /* The last timed run leaves the tree holding all n keys. */

        result.ms[OP_TREE_FIND] = median_ms(5, [&] {
            for (int key : shuffled) g_sink += tree.find(key) != nullptr;
        }) / static_cast<double>(n);

        result.ms[OP_TREE_TRAVERSE] = median_ms(5, [&] {
            tree.in_order_iterative(count_skill, nullptr);
        });
    }

    /* SkillTree, sorted insertion ---------------------------------------- */
    {
        SkillTree sorted;
        const Clock::time_point a = Clock::now();
        for (std::size_t i = 1; i <= n; ++i) sorted.insert(static_cast<int>(i), "skill");
        const Clock::time_point b = Clock::now();
        result.ms[OP_TREE_INSERT_SORTED] = elapsed_ms(a, b) / static_cast<double>(n);

        const int deepest = static_cast<int>(n);
        result.ms[OP_TREE_FIND_SORTED] = median_ms(5, [&] {
            for (int r = 0; r < reps; ++r) g_sink += sorted.find(deepest) != nullptr;
        }) / reps;
    }

    return result;
}

int main()
{
    const std::size_t sizes[] = { 1000, 10000, 100000 };

    std::printf("Build 6 -- structures by hand -- measured timings\n");
#if defined(NDEBUG) || defined(__OPTIMIZE__)
    std::printf("Optimized build. Milliseconds per operation, median of five runs.\n");
#else
    std::printf("WARNING: this is a debug build. Every number below is a debug\n");
    std::printf("number and belongs nowhere near COMPLEXITY.md.\n");
#endif
    std::printf("n=1k, n=10k, n=100k. (*) means sorted insertion: the tree degenerated.\n\n");

    SizeResult results[3];

    for (int i = 0; i < 3; ++i) {
        const std::size_t n = sizes[i];

        std::vector<int> shuffled(n);
        for (std::size_t k = 0; k < n; ++k) shuffled[k] = static_cast<int>(k);
        std::mt19937 rng(12345u);
        std::shuffle(shuffled.begin(), shuffled.end(), rng);

        results[i] = measure_size(n, shuffled);
        std::printf("measured n=%zu\n", n);
        std::fflush(stdout);
    }

    std::printf("\n%-28s %-15s %10s %10s %10s\n",
                "operation", "predicted", "n=1k", "n=10k", "n=100k");
    std::printf("%s\n", std::string(76, '-').c_str());

    for (int op = 0; op < OP_COUNT; ++op) {
        std::printf("%-28s %-15s %10.6f %10.6f %10.6f\n",
                    OP_NAMES[op], OP_PREDICTED[op],
                    results[0].ms[op], results[1].ms[op], results[2].ms[op]);
    }

    std::printf("\nsink: %lld\n", g_sink);
    return 0;
}
