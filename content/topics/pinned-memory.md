---
id: pinned-memory
title: "Faster copies with pinned memory"
sources:
  - "Lecture 8 - GPU and CUDA.pdf"
---

The previous lesson kept the GPU busy inside a kernel. This lesson and the next go back to the cost outside the kernel: earlier in Lecture 8, copying data to the GPU and back took 99% of the time of a simple job. This lesson makes each copy faster, by changing only how the host memory is allocated. The next lesson runs copies at the same time as the kernels.

## Pageable memory

Memory you get with `malloc` is **pageable**. The operating system manages memory in **pages**, pieces of a few kilobytes each (often 4 KiB). It may move a page to another place in RAM, or even write it out to disk to make room. Your program does not notice, because addresses are translated behind the scenes.

That freedom is a problem for copies to the GPU. The GPU copies with **DMA** (direct memory access): a piece of hardware that moves data between RAM and the graphics card without the CPU copying each byte. DMA needs the data to stay put in RAM during the copy. Since a pageable page could move, CUDA first copies your data into a buffer of its own that is kept in place, called a **staging buffer**, and only then lets the DMA run. Every copy is done twice.

## Pinned memory

**Pinned** memory, also called **page-locked** memory, is host memory that the operating system promises never to move or write to disk. The DMA hardware can copy straight from it to the GPU, with no staging copy.

:::definition id=def-pageable-memory title="Pageable memory" source="Lecture 8 - GPU and CUDA.pdf"
**Pageable memory**: normal host memory, which the operating system may move or write to disk.
:::

:::definition id=def-pinned-memory title="Pinned (page-locked) memory" source="Lecture 8 - GPU and CUDA.pdf"
**Pinned (page-locked) memory**: host memory that stays in place in RAM, so the GPU can copy it directly.
:::

:::definition id=def-dma title="DMA" source="Lecture 8 - GPU and CUDA.pdf"
**DMA** (direct memory access): hardware that copies data between RAM and a device without the CPU moving each byte.
:::

You get pinned memory with `cudaMallocHost` and free it with `cudaFreeHost`:

```c
float *h_A;
/* instead of malloc */
cudaMallocHost(&h_A, bytes);

/* ... use h_A as usual ... */

/* instead of free */
cudaFreeHost(h_A);
```

`cudaHostAlloc(&h_A, bytes, cudaHostAllocDefault)` does the same thing. If the data is already in a `malloc` buffer, you can pin that buffer where it is, without copying it:

```c
/* pin it */
cudaHostRegister(h_A, bytes, cudaHostRegisterDefault);

cudaMemcpy(d_A, h_A, bytes, cudaMemcpyHostToDevice);

/* unpin it, then free it as usual */
cudaHostUnregister(h_A);
free(h_A);
```

Finish every copy before you unpin or free a buffer.

## What pinned memory bought

The two experiments from earlier were run again, changing only how the host arrays were allocated:

| | CPU | GPU, pageable | GPU, pinned |
| --- | --- | --- | --- |
| `C[i] = A[i] + B[i]` | 62 ms | 147.5 ms | 53.6 ms |
| `C[i] = sin(sin(A[i] · B[i]))` | 249 ms | 147 ms | 53 ms |

The kernels did not change at all. Faster copies alone cut the GPU time by about 2.75 times, and the simple addition went from slower than the CPU to faster than it.

## When to pin

Pinned memory is not free:

- Pinning takes time, so allocate a pinned buffer **once** and reuse it for many copies. Pinning and freeing inside a loop can cost more than it saves.
- Pinned pages cannot be moved or written to disk, so the operating system has less room to work with. Pinning a large share of RAM can slow down the whole computer.

Pin the buffers you copy often, and measure.

Pinned memory has one more benefit: it is what lets a copy run at the same time as other GPU work, which is the subject of the next lesson.

:::check id=chk-pinned-why
Why is a copy from pinned memory to the GPU faster than from memory you got with `malloc`?

- [ ] Pinned memory is a faster kind of RAM chip
- [x] The DMA hardware can copy pinned pages directly, without first copying them into a staging buffer
- [ ] Pinned memory is already on the graphics card

Both are ordinary RAM. The difference is that pinned pages are promised to stay in place, so the copy hardware can read them directly. `malloc` memory first has to be copied into a buffer that stays in place.
:::

## What comes next

Each copy is now faster, but the GPU still waits for all of the input before it computes, and the copy hardware waits while it computes. The next lesson cuts the data into pieces and overlaps the copies with the computing, using CUDA streams.
