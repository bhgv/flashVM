# Synchronous ShaderJob: raw output

[Русский](README.ru.md) · [API](../../../doc/AVM2_SWF10_SHADER_JOB.md)
· [Source movie](ShaderJobMovie.as)

The example builds a version-1 PBJ program in memory: out =
_OutCoord + gain. It sets gain.value = [2, 4], runs a 2 × 2 job
with start(true) and reads packed float2 values from a ByteArray.
It switches the same job to Vector.<Number>, checks failures without
partial publication, pads a short float2 array with zero, and restores the
original metadata default (both via null value and descriptor replacement).
No binary SWF or PBJ is stored.

```sh
python3 flashVM/tests/fixtures/avm2/swf10/run_asc_trace.py \
    --runner build/flashvm_tests_avm2_timeline --ruffle /path/to/ruffle \
    --swf-version 10 flashVM/examples/actionscript/swf10_shader_job/ShaderJobMovie.as
```

[Expected trace](ShaderJobMovie.trace.txt). Both native execution modes
are checked. The final queued job is cancelled before any sample. For real cross-tick progress, see the [queued ShaderJob tutorial](../swf10_shader_async/README.md).
