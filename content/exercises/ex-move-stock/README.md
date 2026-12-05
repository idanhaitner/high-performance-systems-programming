---
title: Move stock between bins without a deadlock
---

A warehouse keeps items in **bins**. Each bin has an `id`, a `count` of items, and its own mutex `lock`. Moving items changes two counts that must change together, and it must also check that the source bin really holds enough items. That check only means something while nobody else can change the count, so you do it **while holding both locks**.

Write `move_stock(from, to, qty)`. If `from` holds at least `qty` items, move them to `to` and return 1. If it holds fewer, move nothing and return 0. Take the two locks in one fixed order, the bin with the **smaller `id` first**, whichever way the items move, and unlock both before returning.

One more case: a worker may ask to move items from a bin into the **same** bin. Nothing needs to move, so return 0 right away. Be careful here. Locking the same mutex twice in one thread waits forever for yourself.

The tests run two threads that move items back and forth between the same two bins thousands of times. A version that freezes makes Run or Submit stop with a time limit.

You are done when Submit shows all six cases passing.

:::example
**Input:** `x` has id 1 and count 10, `y` has id 2 and count 5. Then `move_stock(&x, &y, 4)`.

**Output:** returns 1, `x.count` is 6, and `y.count` is 9
:::

:::example
**Input:** `y.count` is 0. Then `move_stock(&y, &x, 1)`.

**Output:** returns 0, and neither count changes
:::

:::hint
Handle the same-bin case first, with `if (from == to) return 0;`, before you touch any lock.
:::

:::hint
Pick the order with the ids: `Bin *first = from->id < to->id ? from : to;` and `second` is the other one. Lock `first`, then `second`.
:::

:::hint
With both locks held, test `from->count >= qty`. Only when it is true, subtract from `from` and add to `to`. Then unlock both locks and return 1 or 0.
:::

:::case name="one move"
Moving 4 from a bin of 10 into a bin of 5 leaves 6 and 9, and returns 1.
:::

:::case name="the other direction"
Moving from the bin with the bigger id works the same way. It may empty the bin completely: moving 9 out of 9 is allowed.
:::

:::case name="not enough stock"
An empty bin cannot give 1 item. Return 0 and leave both counts as they were. If a count went below 0, you moved before checking.
:::

:::case name="two threads at once"
Two threads move items in opposite directions at the same time. In the end the two bins must still hold 2000 items in all, and neither may go below 0. If the run stops with a time limit here, the threads froze: lock the smaller `id` first, not `from` first.
:::

:::case name="check while locked"
One thread keeps putting single items on a shelf while two others keep taking them off, so the shelf often holds just 1 item. If the shelf went below 0, two threads both saw that 1 item and both took it: the count was checked before the locks were taken. Test `from->count >= qty` only after locking both bins.
:::

:::case name="same bin"
Moving from a bin to itself returns 0 and leaves its count as it was. If the run stops with a time limit right after "check while locked", your code locked the same mutex twice. Return before locking when `from == to`.
:::
