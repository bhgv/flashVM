# Typed temporary registers in ShaderJob

[Русский](README.ru.md) · [Plan API](../../../doc/PBJ_FLOAT_PLAN.md) · [C tutorial](../../embedding/pbj_typed/README.md)

Pixel Bender programs can keep independent float and int temporaries. [ShaderTypedMovie.as](ShaderTypedMovie.as) writes PBJ version 1 into a ByteArray (no binary fixture), keeping the public ShaderData parameters and output in the finite float profile. It converts four floats to signed integers, then reverses the lanes in place and converts them back. The bool conversion treats finite nonzero values as true. Scalar float and integer comparisons place 0/1 into i0.r, which is converted back to each float output lane.

## Build and run

Use the [ASC source harness](../../../tests/fixtures/avm2/swf10/run_asc_trace.py) with the pinned Ruffle ASC imports and a native FlashVM test build, from the repository root:

```sh
python3 flashVM/tests/fixtures/avm2/swf10/run_asc_trace.py \
    --runner build/flashvm_tests_avm2_timeline --ruffle ruffle-asc \
    --swf-version 10 flashVM/examples/actionscript/swf10_shader_typed/ShaderTypedMovie.as
```

The [expected trace](ShaderTypedMovie.trace.txt) checks rounding of ±2.5, aliasing, bool conversion, four comparisons, and unchanged output when conversion exceeds signed32 range. The harness compiles temporary SWFs and checks interpreter and native JIT separately. A SWF 9 variant must reject the Shader API. Public integer/bool uniform parameters and general integer arithmetic are not implemented by this slice; historical GPU behavior is not claimed.
