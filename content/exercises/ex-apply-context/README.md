---
title: A callback with a context
---

A function can take another function as an argument and call it on every element. That function is called a callback. Often the callback needs extra data, such as a limit, that differs from call to call. The usual C way is a context: a `void *` that the caller passes in, and that is handed unchanged to every call of the callback.

```c
typedef void (*Update)(int *x, void *ctx);

struct range {
    int lo, hi;
};
```

Write two functions.

`apply(a, n, f, ctx)` calls `f(&a[i], ctx)` for every `i` from 0 to `n - 1`, in order.

`clamp(x, ctx)` is a callback. `ctx` points to a `struct range`. If `*x` is below `lo`, set it to `lo`. If it is above `hi`, set it to `hi`. Otherwise leave it.

You are done when Submit shows all three cases passing.

:::example
**Input:** `struct range r = {0, 10}; apply(a, 4, clamp, &r);`, where `a` is {-5, 3, 12, 10}

**Output:** `a` is {0, 3, 10, 10}
:::

:::hint
Inside `clamp`, turn the context back into its real type first: `const struct range *r = ctx;`.
:::

:::hint
`apply` knows nothing about ranges. It only passes `ctx` along: `f(&a[i], ctx);`.
:::

:::case name="clamp"
{-5, 3, 12, 10} with the range 0 to 10.
:::

:::case name="context read each time"
`apply` is called twice with the same `struct range`, changed in between.
:::

:::case name="another callback"
`apply` must call whatever function it is given, here one that doubles each value.
:::
