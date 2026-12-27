# Checked integer operations in ShaderJob

[Русский](README.ru.md) · [Plan API](../../../doc/PBJ_FLOAT_PLAN.md) · [C tutorial](../../embedding/pbj_integer/README.md)

[ShaderIntegerMovie.as](ShaderIntegerMovie.as) generates PBJ version 1 directly in a ByteArray. The integer bank performs signed division and remainder (truncating toward zero), multiplication and addition. A second shader exercises historical bitwise NOT, I2B identity, B2F zero and logical AND. A third shader deliberately overflows signed32 during addition; the previous result must remain intact.

## Build and run

From the repository root, with the native JIT-enabled test runner and pinned Ruffle ASC imports:

```sh
python3 flashVM/tests/fixtures/avm2/swf10/run_asc_trace.py \
    --runner build/flashvm_tests_avm2_timeline --ruffle ruffle-asc \
    --swf-version 10 flashVM/examples/actionscript/swf10_shader_integer/ShaderIntegerMovie.as
```

The [expected trace](ShaderIntegerMovie.trace.txt) checks interpreter and native JIT separately. Generated ABC and SWF are temporary. Overflow rejection is the finite CPU profile, not a claim about historical GPU overflow behavior. Public int/bool uniform parameters and the remaining logical operations are not yet implemented.
