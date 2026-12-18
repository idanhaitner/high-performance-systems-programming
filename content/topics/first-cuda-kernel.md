---
id: first-cuda-kernel
title: "Your first kernel: writing it, starting it, checking it"
sources:
  - "Lecture 8 - GPU and CUDA.pdf"
---

The previous lesson showed how each thread finds its element. This lesson turns an ordinary C loop into a kernel, starts it on the GPU, and shows two things beginners often miss: the host does not wait for the kernel, and a kernel can fail without saying so.

## From a loop to a kernel

Here is a plain C function that fills an array with squares:

```c
void compute(float *A, int N) {
    for (int i = 0; i < N; i++)
        A[i] = (float)i * i;
}
```

One thread walks the whole array, one element after another. On the GPU, you remove the loop. Instead, many threads each do **one iteration**, and each one uses its global index as `i`:

```c
__global__ void compute(float *A, int N) {
    int i = blockIdx.x * blockDim.x + threadIdx.x;
    if (i < N)
        A[i] = (float)i * i;
}
```

1. `__global__` marks the function as a kernel: the host starts it and the GPU runs it.
2. The loop counter `i` is replaced by the thread's global index.
3. The guard `if (i < N)` stops the extra threads of the last block.

This works only because the iterations are **independent**: no iteration reads what another one writes. That is the same condition you met with `parallel for` in Lecture 7.

## Starting a kernel

The host starts a kernel with a special syntax, three angle brackets on each side:

```c
myKernel<<<grid, block>>>(arguments);
```

- `grid` is the number of blocks: a plain number, or a `dim3` for a two-dimensional grid.
- `block` is the number of threads in each block, again a number or a `dim3`.
- The arguments are passed to every thread, like a normal function call.

So `compute<<<4, 128>>>(d_A, N);` creates 4 blocks of 128 threads, 512 threads in total, and every one of them runs `compute` with the same `d_A` and `N`. The usual way to choose the numbers is the one from the previous lesson:

```c
int threads = 256;
int blocks = (N + threads - 1) / threads;
compute<<<blocks, threads>>>(d_A, N);
```

:::check id=chk-launch-count
The host runs `fill<<<6, 64>>>(d_out, 300);` and `fill` writes `out[i]` only when `i < 300`. How many threads run `fill`, and how many of them write an element?

- [ ] 64 threads, and 64 write
- [x] 384 threads, and 300 write
- [ ] 300 threads, and 300 write

6 blocks of 64 threads is 384 threads, and every one of them runs the kernel. The guard lets only global indexes 0 to 299 write, so 300 threads write and 84 do nothing.
:::

## Three kinds of function

CUDA adds a word in front of a function to say where it runs and who may call it:

| Word | Called from | Runs on |
| --- | --- | --- |
| `__host__` (or nothing) | the CPU | the CPU |
| `__global__` | the CPU | the GPU: this is a kernel |
| `__device__` | GPU code | the GPU |
| `__host__ __device__` | either | either |

A `__device__` function is a helper that kernels can call, like any small C function:

```c
__device__ float square(float x) {
    return x * x;
}

__global__ void compute(float *A, int N) {
    int i = blockIdx.x * blockDim.x + threadIdx.x;
    if (i < N)
        A[i] = square(i);
}
```

A kernel must return `void`. It cannot hand back a value like a normal function, because thousands of copies run at once. It writes its results into memory instead.

## A first real kernel: sampling a curve

A common first job is to compute a formula at many evenly spaced points. Take `y = sin(√x)` at `N` points from 0 to 2π, with `N` at least 2. Point `i` is at `x = 2π · i / (N − 1)`, so each thread can compute its own `x` from its index. No input array is needed:

```c
__global__ void calculate(float *Y, int N) {
    int i = blockIdx.x * blockDim.x + threadIdx.x;
    if (i < N) {
        /* x = 2π · i / (N − 1) */
        float x = 6.2831853f * i / (N - 1);
        Y[i] = sinf(sqrtf(x));
    }
}
```

`sinf` and `sqrtf` are the `float` versions of `sin` and `sqrt` from `<math.h>`. Every thread computes one point, and no thread needs another thread's result.

## The host does not wait

When the host starts a kernel, the call **returns right away**, usually before the GPU has even begun. The CPU goes on to the next line while the GPU works. This is called an **asynchronous** launch.

```c
calculate<<<blocks, threads>>>(d_Y, N);

/* runs on the CPU while the GPU computes */
do_cpu_work();

/* the host waits here until the GPU is done */
cudaDeviceSynchronize();
```

This is useful: the CPU and the GPU work at the same time. But it means the host must not use the results before the GPU is finished. `cudaDeviceSynchronize()` makes the host wait until all the work it sent to the GPU has ended.

:::definition id=def-asynchronous title="Asynchronous" source="Lecture 8 - GPU and CUDA.pdf"
**Asynchronous**: a call that returns before its work is done, so the caller can keep going.
:::

:::definition id=def-cudadevicesynchronize title="cudaDeviceSynchronize()" source="Lecture 8 - GPU and CUDA.pdf"
**cudaDeviceSynchronize()**: a host function that waits until all work sent to the GPU has finished.
:::

Do not mix this up with `__syncthreads()`, which you will meet later. `__syncthreads()` runs inside a kernel and makes the threads of **one block** wait for each other.

## Checking for errors

A kernel can fail in two different places, and you check them in two different ways:

1. **The launch** itself can be rejected, for example if you ask for more threads per block than the GPU allows (usually 1024). Check it right after the launch with `cudaGetLastError()`.
2. **The run** can fail later, for example if a thread reads through a pointer that does not point to GPU memory, such as an address of host memory. Because the launch returned early, this error only shows up when the host waits, so check the value that `cudaDeviceSynchronize()` returns.

```c
calculate<<<blocks, threads>>>(d_Y, N);

/* was the launch accepted? */
cudaError_t err = cudaGetLastError();
if (err != cudaSuccess) {
    fprintf(stderr, "%s\n", cudaGetErrorString(err));
    return 1;
}

/* did the kernel run correctly? */
err = cudaDeviceSynchronize();
if (err != cudaSuccess) {
    fprintf(stderr, "%s\n", cudaGetErrorString(err));
    return 1;
}
```

`cudaError_t` is the type CUDA uses for error codes, `cudaSuccess` means no error, and `cudaGetErrorString` turns a code into a readable message.

:::trap
A launch that succeeds does not mean the kernel worked. If you skip the second check, a kernel that crashed can leave garbage in your results with no message at all.
:::

:::check id=chk-error-where
A kernel reads through a pointer that holds a host address, which the GPU cannot reach. The host checks `cudaGetLastError()` right after the launch and gets `cudaSuccess`. Where will the error show up?

- [ ] Nowhere, because the launch already succeeded
- [x] In the value returned by the next `cudaDeviceSynchronize()`
- [ ] In the next call to `cudaGetLastError()`, before the kernel has run

The launch was valid, so the first check passes. The bad read happens while the kernel runs on the GPU, after the launch has returned, and the host learns about it when it waits for the GPU.
:::

## What comes next

So far the kernel wrote into `d_Y`, an array in the GPU's memory. The next lesson shows how that memory is created, and how data moves between the host's memory and the device's memory.
