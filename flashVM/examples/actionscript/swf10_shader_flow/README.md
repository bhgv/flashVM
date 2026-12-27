# Structured conditions in ShaderJob

[Русский](README.ru.md) · [Plan API](../../../doc/PBJ_FLOAT_PLAN.md) · [C tutorial](../../embedding/pbj_flow/README.md)

[ShaderFlowMovie.as](ShaderFlowMovie.as) emits a PBJ version-1 program directly into a ByteArray. The first float input is converted to the condition register i0.r, and the remaining two inputs (7, 9) are choices. IF/ELSE/ENDIF write the first output lane, SELECT writes the second. IF tests nonzero; SELECT tests equality to one. The example changes only the condition and verifies both outcomes. A second program fills the documented unused IF, ELSE, ENDIF, SELECT and MOV bytes with 0x9d; both outcomes must be identical. It also checks that a division by zero in a skipped branch does not execute, and that executing the same failing branch preserves the previous result.

## Build and run

From the repository root, with the native JIT-enabled test runner and pinned Ruffle ASC imports:

```sh
python3 flashVM/tests/fixtures/avm2/swf10/run_asc_trace.py \
    --runner build/flashvm_tests_avm2_timeline --ruffle ruffle-asc \
    --swf-version 10 flashVM/examples/actionscript/swf10_shader_flow/ShaderFlowMovie.as
```

The [expected trace](ShaderFlowMovie.trace.txt) runs separately in interpreter and JIT. The SWF and ABC files are temporary and are not tracked. Bytecode branches may only move forward; no looping or full historical GPU precision is claimed.
