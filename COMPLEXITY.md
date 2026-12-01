# COMPLEXITY.md


## Predicted complexity

| Operation | Predicted |
|:--|:--|
| `InventoryList::insert` (front) | O(1) |
| `InventoryList::find` | O(n) |
| `InventoryList::remove` | O(n) |
| `InventoryList::traverse` | O(n) |
| `ActionStack::push` / `pop` | O(1) |
| `ActionStack::find` | O(n) |
| `ActionStack::undo_last_n` | O(1) per action undone |
| `ActionStack::traverse` | O(n) |
| `TurnQueue::enqueue` / `dequeue` | O(1) |
| `TurnQueue::find` | O(n) |
| `TurnQueue::traverse` | O(n) |
| `SkillTree::insert` (average) | O(log n) |
| `SkillTree::find` (average) | O(log n) |
| `SkillTree::traverse` | O(n) |
| `SkillTree::insert*` (sorted input) | O(n) per insert, O(n²) to build |
| `SkillTree::find*` (sorted input) | O(n) |

## Measured timings

Milliseconds per operation. `*` means sorted insertion: the tree degenerated.

| Operation | Predicted | n=1k | n=10k | n=100k |
|:--|:--|--:|--:|--:|
| `InventoryList::insert` | O(1) | 0.000020 | 0.000034 | 0.000035 |
| `InventoryList::find` | O(n) | 0.002619 | 0.031983 | 0.420885 |
| `InventoryList::remove(miss)` | O(n) | 0.001625 | 0.028697 | 0.347960 |
| `InventoryList::traverse` | O(n) | 0.004200 | 0.032900 | 0.368300 |
| `ActionStack::push` | O(1) | 0.000023 | 0.000032 | 0.000034 |
| `ActionStack::pop` | O(1) | 0.000020 | 0.000014 | 0.000020 |
| `ActionStack::find(bottom)` | O(n) | 0.001240 | 0.027470 | 0.386615 |
| `ActionStack::undo_last_n` | O(1) per undo | 0.000011 | 0.000017 | 0.000019 |
| `ActionStack::traverse` | O(n) | 0.001800 | 0.032300 | 0.383000 |
| `TurnQueue::enqueue` | O(1) | 0.000020 | 0.000035 | 0.000037 |
| `TurnQueue::dequeue` | O(1) | 0.000014 | 0.000015 | 0.000021 |
| `TurnQueue::find(tail)` | O(n) | 0.002496 | 0.035614 | 0.409055 |
| `TurnQueue::traverse` | O(n) | 0.001500 | 0.030500 | 0.448300 |
| `SkillTree::insert` | O(log n) | 0.000073 | 0.000106 | 0.000181 |
| `SkillTree::find` | O(log n) | 0.000039 | 0.000062 | 0.000137 |
| `SkillTree::traverse` | O(n) | 0.004700 | 0.073500 | 1.717400 |
| `SkillTree::insert*` | O(n) | 0.000931 | 0.024670 | 0.312342 |
| `SkillTree::find*` | O(n) | 0.002025 | 0.037941 | 0.442240 |

## Where the measurement disagreed with the prediction

**O(1) was not perfectly flat.** Insert takes about 20 ns at n=1k and about
35 ns at n=100k. The work per insert is constant, but with 100k nodes the new
one usually sits outside the cache, so touching it is slower. Pop and dequeue
stay near 15 ns.

**O(log n) grew a little faster than log n.** Tree find cost 3.5 times more
over a 100 times size increase, where log n predicts about 1.7 times. The
search still compares the right number of keys. The extra time is memory. At
100k the nodes are spread across the heap, so each step misses the cache.

**The degenerate tree is the real surprise.** Find on the sorted tree is
linear, as predicted: 2 us, then 38 us, then 442 us, about 3200 times the
balanced tree at 100k. The build is worse. Sorted inserts take about 31
seconds for 100k keys, against 18 ms shuffled, because every insert walks the
whole right spine. Each insert is O(n), so the build is O(n²).

**Same Big-O, different constants, smaller than expected.** The three linear
finds at 100k cost 421, 409, and 387 us. I expected the stack's integer
compare to win clearly, but `strcmp` usually fails on the first character, so
the difference is small. Tree traversal costs 1.72 ms against the list's
0.37 ms, because the tree walk pushes and pops every node on its explicit
stack.
