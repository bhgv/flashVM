# Checked integer operations in ShaderJob

[Русский](README.ru.md) · [Plan API](../../../doc/PBJ_FLOAT_PLAN.md) · [C tutorial](../../embedding/pbj_integer/README.md)

[ShaderIntegerMovie.as](ShaderIntegerMovie.as) generates PBJ version 1 directly in a ByteArray. The integer bank performs signed division and remainder (truncating toward zero), multiplication and addition. A second shader exercises historical bitwise NOT, I2B identity, B2F zero and logical AND. A third shader deliberately overflows signed32 during addition; the previous result must remain intact.

## Build and run

From the repository root, use `native-as3-movie` and a JIT-enabled AVM2 timeline runner. The script compiles SWF 10 with and without FIR optimization.

```sh
bash external/tests/network-pbj.sh build/native-as3/native-as3-movie \
    build/flashvm_tests_avm2_timeline \
    flashVM/examples/actionscript/swf10_shader_integer/ShaderIntegerMovie.as
```

The [expected trace](ShaderIntegerMovie.trace.txt) checks interpreter and native JIT separately. Generated ABC and SWF are temporary. Overflow rejection is the finite CPU profile, not a claim about historical GPU overflow behavior. Public int/bool uniform parameters and the remaining logical operations are not yet implemented.
