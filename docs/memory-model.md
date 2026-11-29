# Ran 1.0 memory model

Ran 1.0 uses a small hybrid model for the interpreter's `[i64]` arrays. It intentionally does not promise a general-purpose ownership system for arbitrary objects yet.

## Automatic arrays: deterministic reference counting

Array literals (`[1, 2, 3]`) are automatic values. The IR interpreter stores their backing storage in `Arc<Mutex<ArrayStorage>>`; copying an array value into a variable or typed function parameter clones a reference, rather than copying the elements. The backing vector is dropped by Rust when its last runtime reference leaves the interpreter's maps/scopes. There is no tracing collector and no stop-the-world GC pause. Today arrays contain only `i64`, so array-to-array reference cycles cannot be constructed through the language.

```rn
fn increment(values: [i64]) {
    values[0] = values[0] + 1;
}
fn main() {
    let values = [40, 2];
    increment(values);
    print(values[0]);
}
```

This describes the interpreter/runtime ownership behavior, not a claim that every native backend already has identical RC lowering. Backend parity must be tested whenever the array subset expands.

## Explicit/manual arrays

`alloc_array(length)` allocates a zero-filled heap array whose contents are under explicit user control. `free(array)` accepts only such an array, clears its payload and marks all aliases as freed; a second free and later access are reported as runtime errors. Array literals cannot be passed to `free`.

```rn
fn main() {
    let mut scratch = alloc_array(4096);
    scratch[0] = 7;
    print(scratch[0]);
    free(scratch);
}
```

The current implementation still uses an `Arc` handle internally so aliases can be invalidated safely. “Manual” describes when the payload is released, not a promise of zero reference-count bookkeeping. `free` invalidates every alias to that allocation; it does not create a unique mutable borrow.

## Scope, current limits, and next steps

- Automatic reference-counted storage is the default for array literals and ordinary array copies.
- `alloc_array`/`free` is the explicit manual escape hatch.
- There is no `#memory(arc|manual)` directive or per-block mode switch in 1.0; do not imply that the compiler can currently disable RC bookkeeping around arbitrary code.
- Arenas/regions are not in 1.0. A future design should use an opaque arena handle, allocate many scratch arrays from it, and invalidate/reset the whole region at a frame/level boundary, with generation checks to prevent stale-handle use.
- Cyclic graphs, user-defined reference types, destructors/finalizers, weak references, and native-backend ARC parity remain out of scope.

The model is deterministic for the current non-cyclic array subset and needs no tracing GC. The manual API remains intentionally narrow until ownership and aliasing can be represented statically or checked consistently in every backend.
