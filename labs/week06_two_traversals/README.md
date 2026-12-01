# Concept Lab 6 — Two Traversals, One Tree

**Due Saturday.** Do this lab *before* Build 6, not after. The order is the
instruction: the lab isolates tree traversal in a small program where
nothing else is going wrong, so when Build 6's bestiary tree misbehaves you
are debugging one thing instead of two.

## What is here

| | |
|:--|:--|
| `two_traversals.h` | The supplied interface: the node, the `Trail` sink, the `DepthMeter`, your `NodeStack`, the five trees. Read it; do not edit it. |
| `traversals.cpp` | **Yours.** Four `// TODO:` bodies and nothing else. |
| `bestiary_tree.cpp` | Supplied. The five trees, built by real BST insertion, and the expected in-order listings. Do not edit. |
| `two_traversals.cpp` | The driver. Runs both walks on all five trees and prints the measured depths. You do not need to edit it. |
| `tests.cpp` | The supplied tests — the acceptance criteria as code. Do not edit. |
| `ANALYSIS.md` | Your report. **This is what you submit.** |

## How to build and run

From the top of the repository:

```bash
cmake --preset course-debug
cmake --build --preset course-debug
./build/course-debug/two_traversals
./build/course-debug/two_traversals_tests
```

The scaffold compiles and runs as delivered. It prints empty traversals and
`37 check(s) FAILED`, which is the correct starting state.

Work the TODOs in the order they appear: `NodeStack::push`, `NodeStack::pop`,
then `traverse_recursive`, then `traverse_iterative`. Test 1 in `tests.cpp`
exercises the stack on its own, before anything is built on it, so that a
broken stack reads as a broken stack instead of as a broken traversal.

## The one rule

**The iterative traversal uses the stack you wrote. No standard-library
stack or container in `traversals.cpp` — no `std::stack`, no `std::vector`,
no `std::deque`, no `std::array`, no `std::list`.**

Two reasons, and the second one is the real one.

The first: writing the explicit stack *is* the Week 6 skill. The lesson of
this week is that recursion is not free — it is a stack you did not write
and cannot see. You only learn that by writing the one you can see. Reaching
for `std::stack` is a way of not doing the assignment while producing
correct output, and correct output is not what is being assessed here.

The second: `std::stack` would destroy the measurement. It has no
high-water mark. It cannot tell you how deep it ever got, only how deep it
is now, which at the end of a traversal is zero for every input. The whole
second half of this lab is a number you have to be able to read off, and
`NodeStack::peak_depth()` is where you read it off. That is why
`peak_depth()` is supplied to you already written: the only way to end up
with a wrong number is to fail to maintain `peak_` in `push()`.

`traversals.cpp` has a `#error` guard at the top that trips if one of those
headers gets included. It is a convenience, not a security measure.

## The numbers are measured, not estimated

Both halves of the measurement are instrumentation you are given:

- **Recursion.** `DepthMeter` counts frames. Thread it through —
  `enter()` after the null check, `leave()` on the way out — and `peak` is
  the deepest the recursion ever got. Call `enter()` before the null check
  instead and you will count the null children too and report a peak one
  too large; the tests check the exact value on all five trees, so that
  mistake surfaces immediately rather than in your write-up.
- **Iteration.** `NodeStack::peak_depth()` is the stack's own high-water
  mark. `pop()` must not lower it.

`./build/course-debug/two_traversals` prints both columns for all five
trees in one table. That table is what goes into `ANALYSIS.md`. Do not
reason out a depth you could have read.

## The five trees, and why there are five

`empty` and `single` are not edge cases bolted on to satisfy a rubric. They
are where traversals break: a recursive walk that handles the empty tree in
the caller instead of as its base case, and an iterative walk whose loop
condition is `while (!stack.empty())`, both work fine on the balanced tree
and both fail on these two.

`degenerate` is the sorted-insertion tree the spec tells you to measure —
twelve keys inserted in ascending order, so every key went right and the
tree is a twelve-node right spine.

`descending` is the same twelve monsters inserted in the other order: a
twelve-node **left** spine. Same node count, same height, byte-identical
in-order output. It is supplied so that the flip in your recommendation is
a measurement too, and not a thing you asserted. Your two columns will not
look the same on those two rows, and `ANALYSIS.md` asks you why.

## Scope

Small on purpose. This is not Build 6. One tree type, one traversal order,
two implementations, one stack. No balancing, no deletion, no iterators, no
templates. If you are writing a rotation, you have left the lab.
