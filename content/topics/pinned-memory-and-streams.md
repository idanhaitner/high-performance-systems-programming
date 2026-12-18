---
id: pinned-memory-and-streams
title: "Faster copies: pinned memory and CUDA streams"
sources:
  - "Lecture 8 - GPU and CUDA.pdf"
---

Earlier in Lecture 8, copying data to the GPU and back took 99% of the time of a simple job. This lesson attacks that cost in two ways. Pinned memory makes each copy faster. CUDA streams let copies and kernels run at the same time, so the GPU computes on one part of the data while the next part is still arriving. It ends with a summary of all of Lecture 8.

## Pageable memory

Memory you get with `malloc` is **pageable**. The operating system manages memory in **pages**, blocks of a few kilobytes. It may move a page to another place in RAM, or even write it out to disk to make room. Your program does not notice, because addresses are translated behind the scenes.

That freedom is a problem for copies to the GPU. The GPU copies with **DMA** (direct memory access): a piece of hardware that moves data between RAM and the graphics card without the CPU copying each byte. DMA needs the data to stay put in RAM during the copy. Since a pageable page could move, CUDA first copies your data into a special buffer that cannot move, called a staging buffer, and only then lets the DMA run. Every copy is done twice.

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
cudaMallocHost(&h_A, bytes);     /* instead of malloc */
/* ... use h_A as usual ... */
cudaFreeHost(h_A);               /* instead of free */
```

`cudaHostAlloc(&h_A, bytes, cudaHostAllocDefault)` does the same thing. If the data is already in a `malloc` buffer, you can pin that buffer where it is, without copying it:

```c
cudaHostRegister(h_A, bytes, cudaHostRegisterDefault);   /* pin it */
cudaMemcpy(d_A, h_A, bytes, cudaMemcpyHostToDevice);
cudaHostUnregister(h_A);                                 /* unpin it */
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

:::check id=chk-pinned-why
Why is a copy from pinned memory to the GPU faster than from memory you got with `malloc`?

- [ ] Pinned memory is a faster kind of RAM chip
- [x] The DMA hardware can copy pinned pages directly, without first copying them into a staging buffer
- [ ] Pinned memory is already on the graphics card

Both are ordinary RAM. The difference is that pinned pages are promised to stay in place, so the copy hardware can read them directly. `malloc` memory first has to be copied into a buffer that stays in place.
:::

## Why wait for all the data?

Look at vector addition again. Each element of `C` depends only on the same element of `A` and `B`. Yet the program copies **all** of `A` and `B`, then computes **all** of `C`, then copies **all** of `C` back. While the copy runs, the GPU's compute units sit idle. While the kernel runs, the copy hardware sits idle.

Better: cut the arrays into pieces. As soon as the first piece has arrived, compute on it, while the second piece is being copied in. As soon as the first piece is computed, copy it out, while the second is computed and the third arrives.

## CUDA streams

A **stream** is a queue of GPU work: copies, kernel launches, and events. Work in **one** stream runs in order, one item after another. Work in **different** streams has no order between them, so the GPU may run it at the same time.

:::definition id=def-stream title="Stream" source="Lecture 8 - GPU and CUDA.pdf"
**Stream**: an ordered queue of work sent to the GPU. Work in one stream runs in order; work in different streams may overlap.
:::

A stream is just a queue. It is not a thread, a block, or a piece of hardware.

Until now, every launch and copy went into the **default stream**, which is why the copy after a kernel always waited for it. To create and use your own stream:

```c
cudaStream_t stream;
cudaStreamCreate(&stream);

cudaMemcpyAsync(d_A, h_A, bytes, cudaMemcpyHostToDevice, stream);
myKernel<<<blocks, threads, 0, stream>>>(d_A, N);

cudaStreamSynchronize(stream);     /* wait for this stream only */
cudaStreamDestroy(stream);
```

- `cudaMemcpyAsync` is the version of `cudaMemcpy` that returns at once and puts the copy in a stream. For it to overlap with other work, the host memory must be **pinned**.
- The launch now has four values in the angle brackets: blocks, threads, the bytes of extra shared memory to give each block at launch time (0 here, for none), and the stream.

## Asynchronous is not the same as concurrent

Two words that are easy to mix up:

- **Asynchronous** is about the **host**: the call returns at once, and the CPU can do other work.
- **Concurrent** is about the **GPU**: two pieces of GPU work actually run at the same time.

If you put a copy, a kernel, and a copy into one stream, all three calls are asynchronous, but they run one after another on the GPU. Only work in different streams can be concurrent.

:::check id=chk-async-concurrent
The host puts a copy in, a kernel, and a copy out into the same stream, using `cudaMemcpyAsync` and a launch with that stream. Which is true?

- [x] The three calls return at once, but the GPU runs the three items one after another
- [ ] The three items run at the same time on the GPU, because every call is asynchronous
- [ ] The host waits at each call until that item has finished

All three calls are asynchronous, so the host moves on at once. But one stream keeps its items in order, so the kernel waits for the copy in, and the copy out waits for the kernel.
:::

## The legacy default stream

The default stream has one more catch. In its classic behavior, work in the default stream waits for work in **every** other stream, and other streams wait for it. One stray launch without a stream can make your separate streams take turns again. If you want overlap, put all the work in streams you created. A stream created with `cudaStreamCreateWithFlags(&s, cudaStreamNonBlocking)` does not wait for the default stream.

## Cutting the data into chunks

With `S` streams, give each stream one chunk of the arrays. With `N = 16` elements and `S = 4` streams, each chunk has 4 elements: stream 0 takes elements 0 to 3, stream 1 takes 4 to 7, and so on. Stream `s` starts at element `offset = s * chunkSize`:

```c
int chunkSize = (N + S - 1) / S;
for (int s = 0; s < S; s++) {
    int off = s * chunkSize;
    if (off >= N) break;
    int n = N - off < chunkSize ? N - off : chunkSize;     /* the last chunk may be shorter */
    size_t b = (size_t)n * sizeof(float);

    cudaMemcpyAsync(d_A + off, h_A + off, b, cudaMemcpyHostToDevice, stream[s]);
    cudaMemcpyAsync(d_B + off, h_B + off, b, cudaMemcpyHostToDevice, stream[s]);
    compute<<<(n + threads - 1) / threads, threads, 0, stream[s]>>>(
        d_A + off, d_B + off, d_C + off, n);
    cudaMemcpyAsync(h_C + off, d_C + off, b, cudaMemcpyDeviceToHost, stream[s]);
}
for (int s = 0; s < S; s++)
    cudaStreamSynchronize(stream[s]);
```

1. `off` counts **elements**, and adding it to a `float *` moves that many floats (pointer arithmetic from Lecture 2).
2. `b` counts **bytes**, because the copy functions want bytes.
3. The kernel gets pointers that already start at its chunk, so inside it, `i` runs from 0 to `n − 1` and the guard is `if (i < n)`.
4. Inside each stream the order is copy in, compute, copy out. Different streams may overlap.

:::check id=chk-chunk-offset
`N = 1000`, `S = 3` streams, and `chunkSize = (N + S - 1) / S`. Which elements does stream 2 handle?

- [ ] 666 to 999
- [x] 668 to 999
- [ ] 667 to 1000

`chunkSize = 1002 / 3 = 334`. Stream 2 starts at `2 × 334 = 668`, and its chunk is the shorter rest: `1000 − 668 = 332` elements, from 668 to 999.
:::

## How much overlap can give

A GPU typically has separate hardware for copying in, for computing, and for copying out, so the three can work at once on different chunks. Suppose each of the three steps takes the same time `t` for one chunk, and there are `S` chunks.

- **One after another:** every chunk takes 3 steps, so $T_{\text{seq}} = 3St$.
- **Overlapped, like an assembly line:** after the first chunk fills the line, one chunk finishes every `t`, so $T_{\text{pipe}} = (S + 2)t$.

With `S = 4`: 12t against 6t, a speedup of **2**. This is the best case: equal steps, real copy-and-compute hardware, and no extra costs. Real gains are smaller.

:::check id=chk-pipeline-time
A job is cut into 6 chunks, and copying in, computing, and copying out each take 10 ms per chunk. With ideal overlap, how long does the whole job take, compared with 180 ms without overlap?

- [ ] 60 ms
- [x] 80 ms
- [ ] 30 ms

Without overlap: 3 × 6 × 10 = 180 ms. With ideal overlap: (6 + 2) × 10 = 80 ms. The first chunk needs 30 ms to pass all three steps, and then a chunk finishes every 10 ms.
:::

## Waiting, and what overlap needs

Three ways for the host to wait:

| Call | Waits for |
| --- | --- |
| `cudaDeviceSynchronize()` | all work sent to the GPU |
| `cudaStreamSynchronize(s)` | the work sent to stream `s` |
| `cudaEventSynchronize(e)` | the moment the GPU reaches event `e` |

Events can also link streams: one stream records an event when its result is ready, and another stream waits for that event before starting work that needs the result.

Overlap only happens when all of these hold: the host buffers are pinned, the work is in separate streams with no order between them, the GPU has hardware that can copy and compute at once, and the chunks are big enough that each step is worth starting.

## What streams bought

An old experiment ran a heavier kernel, `C[i] = sin(0 + A[i] · B[i]) + … + sin(99 + A[i] · B[i])`, on 25.6 million elements with pinned memory. The CPU took 9,516 ms.

| | GPU, end to end | Speedup over the CPU |
| --- | --- | --- |
| 1 stream | 102 ms | about 93 |
| 4 streams | 63 ms | about 151 |

Four streams cut the GPU time by 38%. To time it, read the clock after waiting for **every** stream, not just the first. And more streams is not automatically better: each chunk adds a little overhead, so measure.

## Putting Lecture 8 together

A GPU program can use three kinds of parallelism at once:

- **Data parallelism**, inside a kernel: one thread per element.
- **Task parallelism**, across streams: independent kernels may run at the same time.
- **Pipeline parallelism**, across steps: copies and computing on different chunks overlap.

And five things to check when making a GPU program fast:

1. **Give the GPU enough work**: enough independent elements to fill many threads, blocks, and warps.
2. **Move less data between host and device**: keep results on the GPU between kernels, and reuse pinned buffers.
3. **Read GPU memory well**: coalesced reads, reuse through shared memory, no bank conflicts.
4. **Balance the resources**: registers, shared memory, block size, and occupancy.
5. **Overlap independent work**: streams and asynchronous copies.

As in Lecture 4, the method is always the same: measure, find the bottleneck, change one thing, check the answer is still right, and measure again. Measure both the kernel time and the end-to-end time. The goal is a correct result in less total time.
