---
id: mesi-transitions
title: "How a line changes state"
sources:
  - "Lecture 6 - MESI Cache Coherence.pptx"
---

The previous lesson gave every cached line one of four states: M, E, S, or I. This lesson gives the rules for how a line moves from one state to another. There are only two kinds of events that change a state: this core uses the line, or another core uses the same line.

## Caches listen to each other

How does a cache even know that another core wants a line? The caches are joined by a shared connection, and every request for a line travels over it. Each cache watches the requests that go by and checks whether it holds a copy of the requested line. This watching is called **snooping**.

So each cache reacts to two kinds of events:

- **Processor events**: its own core reads or writes the line.
- **Snoop events**: it sees that another core wants to read or write the line.

Three kinds of request travel between the caches:

- **Read request.** "I want to read this line." Any cache with a current copy, or memory, sends the bytes.
- **Read for ownership**, often written **RFO**. "I want to write this line, and I do not have it." The requester gets the bytes, and every other copy becomes invalid.
- **Upgrade.** "I already have this line in S, and now I want to write it." No bytes need to travel. Every other copy becomes invalid, and the requester moves to M.

## When this core reads or writes

Start from a line in I, which means this cache has no usable copy.

**Reading.** The core sends a read request. If no other cache has the line, memory sends it and the line becomes **E**: the only copy. If another cache already has it, the line becomes **S**: one of several copies.

**Writing.** From E, the core writes straight away and the line becomes **M**. No message is needed, because nobody else has a copy. This is called a **silent** change. From S, the core must first send an upgrade so the other copies become invalid, and then the line becomes M. From I, the core sends a read for ownership.

![Two paths from I to M. Top path, when nobody else has the line: I goes to E on a read, then E goes to M silently on a write. Bottom path, when another cache has a copy: I goes to S on a read, then S goes to M on a write, after an upgrade request invalidates the other copies.](../assets/figures/mesi-paths.svg)

:::check id=chk-silent-write
Core A holds a line in state E and writes one `int` in it. What does core A have to send to the other caches?

- [x] Nothing: E means no other cache has a copy, so the line just becomes M
- [ ] An upgrade request, so the other copies become invalid
- [ ] The new bytes, so the other caches stay up to date

E already means "the only copy". There are no other copies to throw away, so the change from E to M is silent.
:::

## When another core reads or writes

Now this cache sees another core's request for a line it holds.

**Another core reads the line.** If this cache holds it in **M**, it has the only current bytes, so it sends them, and memory is updated too. Then both copies are in **S**. If this cache holds it in **E**, it moves to **S**. If it holds it in S, it stays in S.

**Another core wants to write the line.** Whatever state this cache was in, its copy becomes **I**. If it was in M, it first sends its current bytes, so nothing is lost.

## The whole table

Every rule above fits in one table. A row is the state this cache holds now. A column is the event.

| Now | This core reads | This core writes | Another core reads | Another core writes |
| --- | --- | --- | --- | --- |
| M | Hit, stay M | Hit, stay M | Send the bytes, M to S | Send the bytes, M to I |
| E | Hit, stay E | Silent, E to M | E to S | E to I |
| S | Hit, stay S | Upgrade, S to M | Stay S | S to I |
| I | Read request, I to E or S | Read for ownership, I to M | Nothing | Nothing |

A **hit** means the core already had what it needed, so the access is fast. Every other cell means a message to other caches, and that takes time.

:::check id=chk-table-m-read
Core A holds a line in state M. Core B reads the same line. What happens?

- [ ] A's copy becomes invalid, and B reads the old bytes from memory
- [x] A sends the current bytes, and both copies end in S
- [ ] B must wait until A writes the line back and evicts it

In M, A has the only current bytes, and memory is stale. A sends them to B, memory is updated, and both copies are now unchanged shared copies, in S.
:::

## What comes next

Rules are easier to remember when you watch them work. The next lesson follows one line through a sequence of reads and writes by two cores, step by step.
