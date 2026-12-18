---
id: tiled-matrix-multiplication
title: "Tiled matrix multiplication: reusing data in shared memory"
sources:
  - "Lecture 8 - GPU and CUDA.pdf"
---

The previous lesson introduced shared memory and `__syncthreads()`. This lesson uses them on the classic GPU example: multiplying two square matrices. You will write the simple version first, see why it reads the same numbers over and over, and then fix that with tiles.

## The simple version: one thread per output element

To multiply two N × N matrices A and B, each element of the result C is a sum along a row of A and a column of B:

$$
C_{i,j} = \sum_{k=0}^{N-1} A_{i,k} \times B_{k,j}
$$

Each output element is independent of the others, so the natural GPU plan is one thread per element of C. A 2D grid gives each thread its `row` and `col`:

```c
__global__ void matmul(const float *A, const float *B, float *C, int N) {
    int row = blockIdx.y * blockDim.y + threadIdx.y;
    int col = blockIdx.x * blockDim.x + threadIdx.x;
    if (row < N && col < N) {
        float sum = 0.0f;
        for (int k = 0; k < N; k++)
            sum += A[row * N + k] * B[k * N + col];
        C[row * N + col] = sum;
    }
}
```

1. Each thread finds its row and column.
2. It walks along row `row` of A and down column `col` of B, adding up the products in `sum`, which lives in a register.
3. It writes one element of C.

This is correct, and with `col` from `threadIdx.x` the reads of B are coalesced. But it wastes reads.

## The waste: everyone reads the same row

Look at the threads that compute row 5 of C. **Every one of them** reads the whole of row 5 of A. And every thread that computes column 7 of C reads the whole of column 7 of B. In a block of 16 × 16 threads, each row of A that the block needs is read by 16 different threads, and each column of B by 16 different threads.

All those reads go to slow global memory, maybe helped by the caches. Each step of the inner loop does 2 calculations (a multiply and an add) for 8 bytes read (two floats). That is 2 / 8 = **0.25 calculations per byte**, a very low arithmetic intensity. The threads spend most of their time waiting for memory.

## The idea: load a tile once, use it many times

Cut the matrices into square **tiles** of 16 × 16. One block of 16 × 16 threads computes one 16 × 16 tile of C. To do that it needs a band of 16 rows of A and a band of 16 columns of B. It walks along those bands one tile at a time, in **phases**:

1. **Load.** Each of the 256 threads copies one element of the current A tile and one of the current B tile from global memory into shared memory.
2. **Wait.** `__syncthreads()`, so both tiles are complete.
3. **Compute.** Each thread adds 16 products from the two tiles in shared memory to its running sum.
4. **Wait again.** `__syncthreads()`, so no thread starts loading the next tiles while another is still reading these.
5. **Move on** to the next pair of tiles, and repeat until the bands are done.

:::definition id=def-tile title="Tile" source="Lecture 8 - GPU and CUDA.pdf"
**Tile**: a small square piece of a matrix that a block loads into shared memory and reuses.
:::

## The code

```c
#define TILE 16

__global__ void matmul_tiled(const float *A, const float *B, float *C, int N) {
    __shared__ float As[TILE][TILE];
    __shared__ float Bs[TILE][TILE];
    int tx = threadIdx.x, ty = threadIdx.y;
    int row = blockIdx.y * TILE + ty;
    int col = blockIdx.x * TILE + tx;
    float sum = 0.0f;

    for (int p = 0; p < (N + TILE - 1) / TILE; p++) {
        int aCol = p * TILE + tx;
        int bRow = p * TILE + ty;
        As[ty][tx] = (row < N && aCol < N) ? A[row * N + aCol] : 0.0f;
        Bs[ty][tx] = (bRow < N && col < N) ? B[bRow * N + col] : 0.0f;
        __syncthreads();                       /* barrier 1: the tiles are ready */

        for (int k = 0; k < TILE; k++)
            sum += As[ty][k] * Bs[k][tx];
        __syncthreads();                       /* barrier 2: safe to overwrite */
    }
    if (row < N && col < N)
        C[row * N + col] = sum;
}
```

Walk through the new parts:

1. `As` and `Bs` are the two tiles in shared memory, one pair per block.
2. Phase `p` covers columns `p * TILE` to `p * TILE + 15` of A, and the same rows of B. Each thread loads the one element at its own `(ty, tx)` position in each tile.
3. When N is not a multiple of 16, the last tiles stick out past the matrix. Those threads load 0.0 instead, and a 0 adds nothing to the sum.
4. The inner loop reads only shared memory.
5. The final guard keeps the threads outside the matrix from writing.

Both barriers are needed. Without the first, a thread could read a tile element that its owner has not loaded yet. Without the second, a fast thread could start the next phase and overwrite a tile element that a slow thread is still reading.

:::check id=chk-tile-barrier2
In the tiled kernel, what can go wrong if the second `__syncthreads()`, the one after the inner loop, is removed?

- [ ] Nothing, because the first barrier already makes the tiles complete
- [x] A thread that finishes early can load the next phase's values into `As` and `Bs` while other threads are still reading the current ones
- [ ] The kernel will not compile, because every `__syncthreads()` needs a partner

The first barrier makes sure the loading is done before anyone reads. The second makes sure the reading is done before anyone loads again. Without it, the next phase's writes can overwrite values that slower threads still need.
:::

## How much is saved

Count the global-memory reads for one phase of a 16 × 16 block:

- **Simple version:** each of the 256 threads reads 16 elements of A and 16 of B in that stretch: 256 × 32 = **8,192** reads.
- **Tiled version:** each thread reads one element of A and one of B: 256 × 2 = **512** reads.

That is 16 times fewer reads, because each loaded value is used by 16 threads. The arithmetic intensity rises from 0.25 to **4 calculations per byte read** from global memory.

:::trap
16 times fewer reads does not mean 16 times faster. The caches already helped the simple version a little, and the tiled version pays for the barriers and the extra index math. Measure to find the real gain.
:::

:::check id=chk-tile-reuse-32
With tiles of 32 × 32 instead of 16 × 16, each value loaded into shared memory is used by how many threads of the block?

- [ ] 16
- [x] 32
- [ ] 1024

Each element of an A tile is used by all 32 threads in the same row of the block, and each element of a B tile by all 32 threads in the same column. Bigger tiles mean more reuse, but they also need more shared memory per block.
:::

## What comes next

Tiling cut the reads from global memory, but the threads still wait for some reads. The next lesson shows how the GPU hides that waiting by switching between warps, and what limits how many warps it has to switch between.
