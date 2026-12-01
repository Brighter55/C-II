# Concept Lab 6 — Two Traversals, One Tree

**Name:** Peter Sriphrakhun    **Date:** 2026-12-01

---

## Step 1 — Get both traversals working.

```bash
cmake --preset course-debug
cmake --build --preset course-debug
./build/course-debug/two_traversals
./build/course-debug/two_traversals_tests
```

Every check in `two_traversals_tests` must say `ok` before you fill in the
rest of this file.

**Test result:** 0 check(s) failed.

**Did your two traversals produce byte-identical output on all five trees,
including the empty tree and the single-node tree?**  yes

---

## Step 2 — The measured table.

| Tree | Nodes | Height | Recursive peak depth | Iterative peak depth |
|:--|--:|--:|--:|--:|
| empty | 0 | 0 | 0 | 0 |
| single | 1 | 1 | 1 | 1 |
| balanced | 15 | 4 | 4 | 4 |
| degenerate (ascending inserts) | 12 | 12 | 12 | 1 |
| descending (descending inserts) | 12 | 12 | 12 | 12 |

**Where did each number come from?**

*Recursive column:* `DepthMeter::peak`, updated by `DepthMeter::enter()`
(`two_traversals.h:70`) every time `traverse_recursive` enters a frame that
holds a real node (`traversals.cpp:112`), and balanced by `meter.leave()` on
the way out (`traversals.cpp:116`).

*Iterative column:* `NodeStack::peak_depth()` (`two_traversals.h:106`),
maintained by the line `if (count_ > peak_) peak_ = count_;` inside
`NodeStack::push` (`traversals.cpp:67`). `pop` does not touch `peak_`, so the
number stays at the deepest the stack ever got.

---

## Step 3 — The two spines.

`degenerate` and `descending` have the same node count, the same height, and
byte-identical in-order output. One of your two columns is the same in both
rows and the other is not.

**Which column changed, and by how much?**

*My answer:* The iterative column. It went from 1 on the right spine to 12
on the left spine, a change of 11. The recursive column stayed at 12 on both,
because the recursion's depth is the tree height and both trees are 12 tall.

**Why?** Walk through what your iterative traversal does to each spine, node
by node, for the first three nodes.

*On the right spine (degenerate):* The first node is `bat(1)`. It has no left
child, so the inner loop pushes `bat(1)` and stops at once. The outer loop
pops it, visits it, and moves the cursor to its right child, `whelp(2)`.
`whelp(2)` also has no left child, so it is pushed and popped in the same
pass. `goblin(3)` is next, the same way. Nothing is ever waiting on the
stack below the current node, so the high-water mark is 1.

*On the left spine (descending):* The root is `ogre(12)`, and it has a left
child. The inner loop pushes `ogre(12)` and moves to `brood(11)`, pushes
that, and moves to `packleader(10)`, pushes that. Before a single node is
visited, the stack already holds 12, 11, 10, and it keeps growing to the
bottom of the spine, so the high-water mark is 12. Then each pop visits the
next key in order, and each right child is null.

---

## Step 4 — The two bounds.

`NodeStack::capacity` is 64. That is a number somebody chose and wrote down.

**What does your iterative traversal do when a tree is deeper than 64?**

*My answer:* `push` checks `count_ == capacity` and returns false without
changing the stack (`traversals.cpp:65`). My traversal currently ignores that
return value, so a tree taller than 64 would silently drop those nodes and
print an incomplete listing. The important part is that the failure is a
return value: the caller can check `peak_depth()`, or the traversal can be
changed to return a status, and then retry with a bigger stack or a
heap-allocated one. It does not crash.

**What does your recursive traversal do when a tree is deeper than the call
stack?**

*My answer:* Each frame lives on the native call stack. When that runs out
the process takes an access violation and terminates. There is no return
value and no reliable way to catch it or unwind, so the program is gone.

**One of those two failures can be handled by the calling code and one
cannot. Which, and what does the caller get to do about it?**

*My answer:* The iterative failure can be handled. The caller gets a false
back from `push` (or a status from a changed signature) and can choose a
larger capacity or a heap stack. The recursive failure is a process death
the caller cannot intercept, so nothing can be done about it after the fact.

---

## Step 5 — The recommendation. This is the graded artifact.

*My recommendation:* I would ship the iterative traversal in Build 6. The
engine's bestiary is inserted in a fixed, mostly-ascending order, so the tree
leans right. On a right-leaning tree the explicit stack stays shallow: on the
12-node right spine it peaked at 1 while the recursion peaked at 12. On top
of that, the one failure it has can be detected and handled, while the
recursion's failure kills the process.

*The shape at which it flips:* A left spine, the tree produced by ascending
keys inserted in descending order. There the explicit stack has to hold every
node of the spine before it can visit the first one, so the iterative peak
rises to the tree height and matches the recursion.

*The measured numbers either side of it:* Right spine (ascending inserts):
recursive 12, iterative 1. Left spine (descending inserts): recursive 12,
iterative 12. At that point the iterative version's stack advantage is gone,
and the recursion is the cheaper of the two on that shape because it does the
same depth with none of the push/pop bookkeeping. The balanced tree is 4 and
4, a tie.

---

## Step 6 — Build 6.

*My answer:* `build_bestiary()` pushes species in a fixed order. Taking the
threat key as the closest analogue to `max_hp`, the order is 12, 10, 5, 14,
16, 18, 22, 26, 20. The 12 is the root, 10 and 5 hang left, and 14, 16, 18,
22, 26 hang right, with 20 landing left of 22. That is not balanced (nine
nodes could be four tall) and it is not a pure spine, but it leans right and
reaches six levels. That is the shape where the iterative traversal's stack
stays at the height of the left path while the recursion walks the full
six levels, so the iterative traversal is the one that goes into the engine.

---

## What is being graded

| | |
|:--|:--|
| All checks in `two_traversals_tests` pass | required |
| Byte-identical output on all five trees, empty and single-node included | required |
| Step 2 table filled in from the program's output, not reasoned out | required — measured, not estimated |
| The iterative traversal uses your `NodeStack`, no standard-library container | required |
| Step 3 explains the flip node by node | required |
| Step 5 names the shape at which the choice flips | **the graded artifact** — passing tests alone is not |

Submit this file, completed, as directed on the assignment page.
