---
id: mesi-states
title: "The four MESI states"
sources:
  - "Lecture 6 - MESI Cache Coherence.pptx"
---

The previous lesson showed that each core keeps its own copies of cache lines, and that the hardware must keep those copies in agreement. To do that, every copy of a line in every cache carries a small label called its **state**. This lesson teaches the four states of the **MESI** protocol. The name is just the first letters of the four states.

## A label on every cached line

Go back to the homework notebooks. Imagine every copied question carries a sticker:

- "Only I have this, and I changed it."
- "Only I have this, and it matches the board."
- "Others may have this too, and it matches the board."
- "Crossed out: do not use."

MESI uses exactly these four stickers. Each core's cache keeps one state for each line it holds. Two cores can have **different** states for the same line at the same moment.

![Four boxes, one per MESI state. M, Modified: the only current copy, memory is out of date. E, Exclusive: the only copy, and memory matches it. S, Shared: one of possibly several copies, all matching memory. I, Invalid: no usable copy.](../assets/figures/mesi-states.svg)

## The four states

- **M, Modified.** This cache has the only current copy of the line, and it has been changed. Main memory is **stale**, which means out of date: it still holds the old bytes.
- **E, Exclusive.** This cache has the only copy of the line, and it has not been changed. Memory holds the same bytes, so memory is current.
- **S, Shared.** This cache has a copy that has not been changed. Other caches may have copies too. Memory is current.
- **I, Invalid.** This cache has no usable copy. Either the line was never loaded, it was thrown out to make room for another line, or it was thrown away because another core wrote it.

:::definition id=def-mesi title="MESI" source="Lecture 6 - MESI Cache Coherence.pptx"
**MESI** is a cache coherence protocol. Each cached copy of a line is in one of four states: **Modified** (only copy, changed, memory stale), **Exclusive** (only copy, unchanged, memory current), **Shared** (possibly one of several unchanged copies, memory current), or **Invalid** (no usable copy).
:::

## What each state allows

The table says what a core may do with its copy in each state:

| State | Can read it | Can write it without asking | Other caches may have a copy | Memory has the current value |
| --- | --- | --- | --- | --- |
| M | Yes | Yes | No | No |
| E | Yes | Yes | No | Yes |
| S | Yes | No | Yes | Yes |
| I | No | No | — | — |

Look at the column "can write it without asking". Only M and E allow it, and in both, no other cache has a copy. That is the "one writer" half of the coherence rule. S allows reading by many caches at once, and that is the "many readers" half.

E and M differ in only one thing: whether memory already holds the current bytes. A line in E becomes M the moment its core writes it.

:::check id=chk-write-needs-ask
Core A holds a line in state S. It wants to write one byte of that line. Can it just write?

- [ ] Yes, S allows reading and writing
- [x] No, other caches may have copies, so it must first get them thrown away
- [ ] No, it must first write the line back to memory

In S, other caches may hold copies. Writing now would leave those copies old. Core A must first ask the other caches to invalidate their copies. The next lesson calls this an upgrade.
:::

## Which combinations can happen

Because only one writer is allowed, some pairs of states can never appear together for the same line:

- If one cache has the line in **M** or **E**, every other cache has it in **I**.
- Any number of caches can have it in **S** at once, while the rest have **I**.

:::check id=chk-state-pair
Two cores hold the same cache line. Which pair of states is possible?

- [ ] Core A in M, core B in S
- [ ] Core A in E, core B in E
- [x] Core A in S, core B in S

M and E each mean "the only copy", so the other cache must be in I. Two copies in S are allowed, because S means unchanged copies that several caches may share.
:::

## What comes next

States change all the time: when a core reads or writes, and when another core reads or writes the same line. The next lesson gives the full set of rules for how a line moves between M, E, S, and I.
