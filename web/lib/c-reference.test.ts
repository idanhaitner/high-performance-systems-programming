import { describe, expect, it } from "vitest";
import { C_REFERENCE, findFunctions, SUGGESTIONS } from "./c-reference";

const top = (query: string, count = 2) => findFunctions(query).slice(0, count).map((entry) => entry.name);

describe("findFunctions", () => {
  it("finds a function from what it does, in plain words", () => {
    expect(top("copy a string")).toEqual(expect.arrayContaining(["strcpy"]));
    expect(top("how long is a string", 3)).toEqual(expect.arrayContaining(["strlen"]));
    expect(top("compare two strings", 2)).toEqual(expect.arrayContaining(["strcmp"]));
    expect(top("allocate an array", 3)).toEqual(expect.arrayContaining(["malloc"]));
    expect(top("free memory", 2)).toContain("free");
    expect(top("make an array bigger", 3)).toContain("realloc");
    expect(top("sort an array", 1)).toEqual(["qsort"]);
  });

  it("finds a function by its name", () => {
    expect(top("strlen", 1)).toEqual(["strlen"]);
    expect(top("memcpy", 1)).toEqual(["memcpy"]);
    expect(top("snprintf", 1)).toEqual(["sprintf / snprintf"]);
  });

  it("finds threads, OpenMP, and CUDA syntax from what it does", () => {
    expect(top("split a loop across threads", 2)).toEqual(expect.arrayContaining(["#pragma omp parallel for"]));
    expect(top("add up in parallel", 2)).toContain("reduction");
    expect(top("which thread am I", 3)).toContain("omp_get_thread_num");
    expect(top("time my code", 3)).toContain("omp_get_wtime");
    expect(top("copy to the GPU", 1)).toEqual(["cudaMemcpy"]);
    expect(top("start a kernel", 2)).toContain("kernel<<<blocks, threads>>>");
    expect(top("wait for all threads", 3)).toEqual(expect.arrayContaining(["#pragma omp barrier"]));
    expect(top("start a thread", 2)).toContain("pthread_create");
    expect(top("uneven loop", 2)).toContain("schedule");
  });

  it("finds threads, OpenMP, and CUDA syntax by name", () => {
    for (const name of ["pthread_join", "omp_test_lock", "nowait", "firstprivate", "cudaMalloc", "__syncthreads", "atomic_fetch_add", "collapse"])
      expect(top(name, 1)).toEqual([name]);
  });

  it("returns nothing for filler or nonsense", () => {
    expect(findFunctions("how do I")).toEqual([]);
    expect(findFunctions("zebra")).toEqual([]);
  });

  it("answers every suggestion it offers", () => {
    for (const suggestion of SUGGESTIONS) expect(findFunctions(suggestion).length).toBeGreaterThan(0);
  });

  it("gives every entry a header, a signature, and an example", () => {
    for (const entry of C_REFERENCE) {
      expect(entry.header && entry.signature && entry.example && entry.does).toBeTruthy();
    }
  });

  it("gives every entry its own name", () => {
    const names = C_REFERENCE.map((entry) => entry.name);
    expect(new Set(names).size).toBe(names.length);
  });
});
