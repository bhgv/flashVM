# PBJ filter bounds C API

[Русский](PBJ_FILTER_BOUNDS.ru.md) · [Header](../include/flashvm/pbj_filter.h) · [Implementation](../src/capi/pbj_filter.c) · [Example](../examples/embedding/pbj_filter/README.md) · [AS3 adapter](AVM2_SWF10_SHADER_FILTER.md)

```c
FVM_Result fvm_pbj_filter_bounds(uint32_t width, uint32_t height,
    const FVM_PbjFilterExtensions *extensions, FVM_PbjFilterBounds *out);
```

The function is independent of VM, GC and display backend. Pass nonzero source bitmap dimensions and four signed extensions in left, top, right, bottom order. On success the output is a rectangle relative to bitmap origin: x = −left, y = −top, width = width + left + right, height = height + top + bottom. Negative sizes are preserved. Double arithmetic is exact for all uint32/int32 arguments and cannot overflow in signed arithmetic. Invalid arguments leave the output unchanged.

This is geometry, not an allocation or image filter. Extreme historical wrapping remains unverified. Interpreter and native JIT call the same AS3 adapter and C function. See [test](../tests/pbj_filter.c).
