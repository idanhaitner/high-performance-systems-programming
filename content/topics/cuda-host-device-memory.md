---
id: cuda-host-device-memory
title: "Two memories: copying data to the GPU and back"
sources:
  - "Lecture 8 - GPU and CUDA.pdf"
---

The previous lesson started a kernel that wrote into an array on the GPU. This lesson explains where that array lives. The CPU and the GPU usually have separate memories, and your program must create memory on the GPU and copy data across by hand. By the end you will have a complete CUDA program.

## Two separate memories

On most computers the graphics card is a separate board with its own memory chips. So there are two memories:

- **Host memory** is the computer's normal RAM. You get it with `malloc`, and CPU code reads and writes it.
- **Device memory**, also called **global memory**, is on the graphics card. You get it with `cudaMalloc`, and GPU threads read and write it.

A kernel cannot read host memory directly, and host code cannot read device memory directly. Data must be **copied** from one to the other. A common naming habit helps you keep track: names that start with `h_` hold host addresses, and names that start with `d_` hold device addresses.

![Two boxes side by side. On the left, the host: the CPU with host memory holding the array h_A, allocated with malloc. On the right, the device: the GPU with device global memory holding d_A, allocated with cudaMalloc. An arrow labeled H2D, host to device, goes from h_A to d_A, and an arrow labeled D2H, device to host, goes back.](../assets/figures/host-device-memory.svg)

## Getting and freeing device memory

The device versions of `malloc` and `free` look almost the same:

```c
size_t bytes = N * sizeof(float);

/* N floats in host memory */
float *h_A = (float *)malloc(bytes);

/* N floats in device memory */
float *d_A;
cudaMalloc(&d_A, bytes);

/* ... use them ... */

cudaFree(d_A);
free(h_A);
```

Notice the one difference: `malloc` **returns** the address, but `cudaMalloc` **writes** it into a pointer you pass, which is why you give it `&d_A`, a pointer to a pointer (Lecture 2). `cudaMalloc` uses its return value for an error code instead.

Two things to remember:

1. `d_A` is an ordinary variable in host memory. Its **value** is an address on the GPU. The host can pass it to kernels and to copy functions, but it must never read `d_A[0]` itself.
2. Neither `malloc` nor `cudaMalloc` sets the memory to zero. The new memory holds whatever was there before.

:::check id=chk-dptr
The host program has `float *d_A;` and calls `cudaMalloc(&d_A, 400);`. Which statement is true?

- [ ] `d_A` is stored in GPU memory, so host code cannot use it at all
- [x] `d_A` is stored in host memory and holds a GPU address, so the host may pass it to a kernel but must not read `d_A[0]`
- [ ] After the call, `d_A[0]` to `d_A[99]` are all 0.0

The variable itself is a normal host variable. Its value points into device memory, which host code cannot read directly. And `cudaMalloc`, like `malloc`, does not clear the memory.
:::

## Copying with cudaMemcpy

`cudaMemcpy` copies bytes between the two memories:

```c
cudaMemcpy(destination, source, bytes, direction);
```

The order is the same as the C function `memcpy`: **where to, where from, how many bytes**. The last argument says which way the data goes:

```c
/* host → device, called "H2D" */
cudaMemcpy(d_A, h_A, bytes, cudaMemcpyHostToDevice);

/* device → host, called "D2H" */
cudaMemcpy(h_A, d_A, bytes, cudaMemcpyDeviceToHost);
```

There are also `cudaMemcpyDeviceToDevice` and `cudaMemcpyHostToHost`, for copies inside one memory.

:::trap
`bytes` is a number of **bytes**, not elements. For `N` floats it is `N * sizeof(float)`. Passing `N` copies only a quarter of the array.
:::

## A complete program

Here is the curve-sampling kernel from the previous lesson with a full `main`. Error checks and `#include` lines are left out to keep it short:

```c
int main(void) {
    int N = 1000000;
    size_t bytes = N * sizeof(float);

    /* 1. host memory */
    float *h_Y = (float *)malloc(bytes);

    /* 2. device memory */
    float *d_Y;
    cudaMalloc(&d_Y, bytes);

    /* 3. start the kernel */
    int threads = 256;
    int blocks = (N + threads - 1) / threads;
    calculate<<<blocks, threads>>>(d_Y, N);

    /* 4. copy the results back */
    cudaMemcpy(h_Y, d_Y, bytes, cudaMemcpyDeviceToHost);

    /* 5. use them */
    printf("%f\n", h_Y[0]);

    /* 6. free both */
    cudaFree(d_Y);
    free(h_Y);
    return 0;
}
```

There is no copy from host to device here, because each thread computes its own `x` from its index. The kernel needs no input.

## Why no cudaDeviceSynchronize here?

The previous lesson said a launch returns before the kernel finishes. So is `h_Y[0]` ready when `printf` runs? Yes, for two reasons.

1. Work that the host sends to the GPU goes into a queue called a **stream**, and work in one stream runs **in order**. The kernel and the copy both go into the same default stream, so the copy only starts after the kernel has finished.
2. A device-to-host `cudaMemcpy` does not return until the data is in host memory.

So when `cudaMemcpy` returns, the kernel has finished and the results are in `h_Y`. The last lesson of Lecture 8 comes back to streams.

:::check id=chk-sync-needed
The host starts a kernel that writes `d_C`, then calls `cudaMemcpy(h_C, d_C, bytes, cudaMemcpyDeviceToHost)`, then prints `h_C[0]`. Is a `cudaDeviceSynchronize()` needed between the launch and the copy for the printed value to be right?

- [x] No: the copy waits in the same queue until the kernel ends, and returns only once the data is in host memory
- [ ] Yes: without it the copy may run while the kernel is still writing
- [ ] Yes: `cudaMemcpy` returns before the copy is done

The kernel and the copy go into the same default stream, which runs its work in order, and a device-to-host `cudaMemcpy` returns only after the data has arrived. A sync is needed only when the host wants to wait without copying, for example before reading a clock.
:::

## The usual pattern: vector addition

Most simple CUDA programs follow the same five steps. Here they are for adding two arrays, `C[i] = A[i] + B[i]`:

```c
__global__ void vectorAdd(const float *A, const float *B,
                          float *C, int N) {
    int i = blockIdx.x * blockDim.x + threadIdx.x;
    if (i < N)
        C[i] = A[i] + B[i];
}
```

```c
/* allocate h_A, h_B, h_C with malloc,
   and d_A, d_B, d_C with cudaMalloc */

/* inputs in */
cudaMemcpy(d_A, h_A, bytes, cudaMemcpyHostToDevice);
cudaMemcpy(d_B, h_B, bytes, cudaMemcpyHostToDevice);

/* compute */
vectorAdd<<<blocks, threads>>>(d_A, d_B, d_C, N);

/* result out */
cudaMemcpy(h_C, d_C, bytes, cudaMemcpyDeviceToHost);

/* free all six */
```

**Allocate, copy in, compute, copy out, free.** With `A = {1, 2, 3, 4}` and `B = {5, 6, 7, 8}`, thread 0 computes 6, thread 1 computes 8, and so on, and `h_C` ends as `{6, 8, 10, 12}`.

## Check every call

Almost every CUDA function returns a `cudaError_t`. Any of them can fail:

| Call | What can go wrong |
| --- | --- |
| `cudaMalloc` | not enough memory on the GPU |
| `cudaMemcpy` | a wrong pointer or size |
| the kernel launch | a block or grid size the GPU does not allow |
| waiting for the GPU | an error while the kernel ran, such as a bad memory access |
| `cudaFree` | a pointer that is not device memory |

So check the result each time before you rely on it:

```c
cudaError_t err = cudaMalloc(&d_A, bytes);
if (err != cudaSuccess) {
    fprintf(stderr, "%s\n", cudaGetErrorString(err));
    return 1;
}
```

## What comes next

You can now write a complete CUDA program. Is it faster than the CPU? The next lesson measures it, and finds that the answer depends on what you include in the measurement.
