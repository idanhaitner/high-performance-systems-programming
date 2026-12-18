---
id: cuda-streams
title: "CUDA streams: copying and computing at the same time"
sources:
  - "Lecture 8 - GPU and CUDA.pdf"
---

The previous lesson made each copy between the host and the device faster. This lesson hides the copies instead: the GPU computes on one piece of the data while the next piece is still arriving, and sends back finished pieces while it works on the rest. The tool for this is the CUDA stream. The lesson ends with a summary of all of Lecture 8.

## Why wait for all the data?

Look at vector addition again, `C[i] = A[i] + B[i]`. Each element of `C` depends only on the same element of `A` and `B`. Yet the program copies **all** of `A` and `B`, then computes **all** of `C`, then copies **all** of `C` back. While the copy runs, the GPU's cores sit idle. While the kernel runs, the hardware that does the copies sits idle.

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

cudaMemcpyAsync(d_A, h_A, bytes,
                cudaMemcpyHostToDevice, stream);
myKernel<<<blocks, threads, 0, stream>>>(d_A, N);

/* wait for the work in this stream only */
cudaStreamSynchronize(stream);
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

With `S` streams, give each stream one chunk of the arrays. With `N = 16` elements and `S = 4` streams, each chunk has 4 elements: stream 0 takes elements 0 to 3, stream 1 takes 4 to 7, and so on. Stream `s` starts at element `s * chunkSize`.

Here is vector addition with `S` streams, where `S` is a constant such as 4. `h_A`, `h_B`, and `h_C` are pinned, `d_A`, `d_B`, and `d_C` come from `cudaMalloc`, and `vectorAdd` is the kernel from the lesson on copying data:

```c
cudaStream_t stream[S];
for (int s = 0; s < S; s++)
    cudaStreamCreate(&stream[s]);

int chunkSize = (N + S - 1) / S;
for (int s = 0; s < S; s++) {
    int off = s * chunkSize;
    if (off >= N)
        break;
    /* the last chunk may be shorter */
    int n = N - off < chunkSize ? N - off : chunkSize;
    size_t b = (size_t)n * sizeof(float);
    int blocks = (n + threads - 1) / threads;

    cudaMemcpyAsync(d_A + off, h_A + off, b,
                    cudaMemcpyHostToDevice, stream[s]);
    cudaMemcpyAsync(d_B + off, h_B + off, b,
                    cudaMemcpyHostToDevice, stream[s]);
    vectorAdd<<<blocks, threads, 0, stream[s]>>>(
        d_A + off, d_B + off, d_C + off, n);
    cudaMemcpyAsync(h_C + off, d_C + off, b,
                    cudaMemcpyDeviceToHost, stream[s]);
}

for (int s = 0; s < S; s++) {
    cudaStreamSynchronize(stream[s]);
    cudaStreamDestroy(stream[s]);
}
```

1. `off` counts **elements**, and adding it to a `float *` moves that many floats (pointer arithmetic from Lecture 2).
2. `b` counts **bytes**, because the copy functions want bytes.
3. The kernel gets pointers that already start at its chunk, so inside it, `i` runs from 0 to `n − 1` and the guard is `if (i < n)`.
4. Inside each stream the order is copy in, compute, copy out. Different streams may overlap.

:::check id=chk-chunk-offset
`N = 1000` elements are split among `S = 3` streams with `chunkSize = (N + S - 1) / S`. Stream `s` starts at element `s * chunkSize`, and the last chunk stops at the end of the array. Which elements does stream 2 handle?

- [ ] 666 to 999
- [x] 668 to 999
- [ ] 667 to 1000

`chunkSize = 1002 / 3 = 334`. Stream 2 starts at `2 × 334 = 668`, and its chunk is the shorter rest: `1000 − 668 = 332` elements, from 668 to 999.
:::

## How much overlap can give

Many GPUs have separate hardware for copying in, for computing, and for copying out, so the three can work at once on different chunks. (Some have only one copy engine, and then copies in and out take turns.) Suppose each of the three steps takes the same time `t` for one chunk, and there are `S` chunks.

![Two timelines. The top one, one after another, shows copy in, compute, and copy out for four chunks in a single row: twelve equal steps. The bottom one, overlapped, shows three rows: copy in, compute, and copy out. Chunk 0's compute runs while chunk 1 is copied in, and so on, so all four chunks finish after six steps.](../assets/figures/stream-pipeline.svg)

- **One after another:** every chunk takes 3 steps, so the total is `3 × S × t`.
- **Overlapped, like an assembly line:** after the first chunk fills the line, one chunk finishes every `t`, so the total is `(S + 2) × t`. The `+ 2` is the time the first chunk needs to get through the first two steps.

With `S = 4`: 12t against 6t, a speedup of **2**. The more chunks, the closer the speedup gets to 3. This is the best case: equal steps, real copy-and-compute hardware, and no extra costs. Real gains are smaller.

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
