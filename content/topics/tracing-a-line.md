---
id: tracing-a-line
title: "Following one line through two cores"
sources:
  - "Lecture 6 - MESI Cache Coherence.pptx"
---

The previous lesson listed the rules of MESI in a table. This lesson uses them. You will follow one cache line, holding a variable `x`, as two cores read and write it, and write down the state in each cache after every step. This is exactly the kind of trace an exam asks for.

## How to trace

For each step, ask three questions:

1. Which core acts, and does it read or write?
2. What state does that core's cache hold the line in **before** the step? Look up the row and column in the table.
3. What does the **other** core's cache see? Apply the "another core reads" or "another core writes" column to it.

At the start, neither cache has the line, so both are in **I**, and memory holds `x = 0`.

## Step by step

**Step 1. A reads `x`.** A's cache misses and sends a read request. No other cache has the line, so memory sends it. A moves from I to **E**. B stays in I.

**Step 2. B reads `x`.** B misses and sends a read request. A's cache snoops it and sees that it holds the line in E. A moves from E to **S**, and B gets a copy in **S**. Now both have `x = 0`.

**Step 3. A writes `x = 1`.** A holds the line in S, so other copies may exist. A sends an upgrade. B's copy becomes **I**. A moves to **M** and writes. Memory still says 0, so memory is stale.

**Step 4. B reads `x`.** B's copy is invalid, so it sends a read request. A holds the line in M, so A sends the current bytes, and memory is updated too. Both move to **S**, and both see `x = 1`.

**Step 5. B writes `x = 2`.** B holds the line in S, so it sends an upgrade. A's copy becomes **I**, and B moves to **M**.

| After step | Event | Core A | Core B | Memory holds current value? |
| --- | --- | --- | --- | --- |
| start | — | I | I | yes, 0 |
| 1 | A reads | E | I | yes |
| 2 | B reads | S | S | yes |
| 3 | A writes 1 | M | I | no |
| 4 | B reads | S | S | yes, 1 |
| 5 | B writes 2 | I | M | no |

:::check id=chk-trace-step place=text
Two cores start with a line in I. Core A reads it, then core A writes it. What states do A and B hold after the write?

- [x] A in M, B in I
- [ ] A in S, B in S
- [ ] A in E, B in I

A's read finds no other copy, so A gets E. A write in E is silent and moves A to M. B never touched the line, so it stays in I.
:::

## Write miss: read for ownership

One more case. Suppose A holds the line in M, and B, whose copy is invalid, **writes** it. B has neither the bytes nor permission. It sends a **read for ownership**. A sends its current bytes and moves to **I**. B moves from I to **M**, and then writes.

## Practice

:::problem id=prac-mesi-trace title="Trace a line through two cores" source="Lecture 6 - MESI Cache Coherence.pptx" kind=exercise solution_origin=derived
Two cores, A and B. A line holding `x` starts in state I in both caches. The steps run in this order: B reads `x`, then A reads `x`, then A writes `x`, then B writes `x`.

:::check id=prac-mesi-trace-q1
After "B reads `x`", B holds the line in {{=E|S|M}}.

No other cache has the line, so B gets the only copy, unchanged: Exclusive.
:::

:::check id=prac-mesi-trace-q2
After "A reads `x`", A holds the line in {{=S|E|I}} and B holds it in {{=S|E|I}}.

B snoops A's read request while in E, so it moves to S, and A gets a copy in S.
:::

:::check id=prac-mesi-trace-q3
To write while holding the line in S, A sends {{=an upgrade|a read for ownership|nothing}}.

A already has the bytes, so it only asks for the other copies to be invalidated.
:::

:::check id=prac-mesi-trace-q4
After "B writes `x`", A holds the line in {{=I|S|M}} and B holds it in {{=M|E|S}}.

B's copy was invalid, so B sends a read for ownership. A was in M, so it sends its current bytes and becomes I. B becomes M.
:::
:::

## What comes next

Each message in the trace costs time. When two cores keep writing the same line, the line travels back and forth on almost every write. The next lesson shows how that slows programs down, even when the threads never touch the same variable.
