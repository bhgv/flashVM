# Numeric uniforms in ShaderJob

[Русский](README.ru.md) · [Plan API](../../../doc/PBJ_NUMBER_PLAN.md) · [C tutorial](../../embedding/pbj_number/README.md)

[ShaderNumberMovie.as](ShaderNumberMovie.as) builds PBJ version 1 from source. It declares int2, numeric bool and float2 _OutCoord; the float and int banks share a register index. Null restores original defaultValue metadata. The job converts integers only at output, returning four channels to Vector.<Number>.

## Build and run

From the repository root, use `native-as3-movie` and a JIT-enabled AVM2 timeline runner. The script compiles SWF 10 with and without FIR optimization.

```sh
bash external/tests/network-pbj.sh build/native-as3/native-as3-movie \
    build/flashvm_tests_avm2_timeline \
    flashVM/examples/actionscript/swf10_shader_number/ShaderNumberMovie.as
```

The [expected trace](ShaderNumberMovie.trace.txt) checks two pixels, -32768/32767, raw bool, signed fractional truncation, short/empty/sparse Arrays, ignoring even nonnumeric values in the extra tail, replacing and restoring the descriptor, and atomic failure on range, type, explicit null cell and NaN. Compare the output before and after each job; its fourth lane remains the independent x coordinate. ABC and SWF are generated temporarily. Out-of-range and nonfinite historical conversions remain open; the C API accepts exact signed32.

The second program declares two bool2 inputs, computes XOR in the first
register, converts the result via B2I to int2 and then I2F to float2.
It checks two uniform sets, job reuse and atomic refusal of a
noncanonical second lane. The `boolean xor`, `boolean updated` and
`boolean rejected` trace lines show both samples. This is the explicit
[finite CPU profile](../../../doc/PBJ_FLOAT_PLAN.md), not a historical GPU
oracle for arbitrary raw bool values.

The third source-authored PBJ declares bool4 and executes ANY/ALL into distinct int lanes. Check `reduce none`, `reduce some`, and `reduce all` (0/0, 1/0, 1/1). The last reverse-swizzled cell becomes 2; `reduce rejected` verifies that even a decided ANY validates all operands and preserves the previously published pixels.
