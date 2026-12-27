# Numeric uniforms in ShaderJob

[Русский](README.ru.md) · [Plan API](../../../doc/PBJ_NUMBER_PLAN.md) · [C tutorial](../../embedding/pbj_number/README.md)

[ShaderNumberMovie.as](ShaderNumberMovie.as) builds PBJ version 1 from source. It declares int2, numeric bool and float2 _OutCoord; the float and int banks share a register index. Null restores original defaultValue metadata. The job converts integers only at output, returning four channels to Vector.<Number>.

## Build and run

From the repository root with the JIT-enabled native test runner and pinned Ruffle ASC imports:

```sh
python3 flashVM/tests/fixtures/avm2/swf10/run_asc_trace.py \
    --runner build/flashvm_tests_avm2_timeline --ruffle ruffle-asc \
    --swf-version 10 flashVM/examples/actionscript/swf10_shader_number/ShaderNumberMovie.as
```

The [expected trace](ShaderNumberMovie.trace.txt) checks two pixels, -32768/32767, raw bool, defaults, exact arity and preservation of the target on range/fraction errors. ABC and SWF are generated temporarily. The AS3 subset accepts only exact signed16 numeric cells; coercion beyond that subset needs a historical oracle. The C API accepts exact signed32.
