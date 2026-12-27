# Shader metadata without a renderer

[Русский](README.ru.md) · [Example catalog](../../README.md) · [API](../../../doc/AVM2_SWF10_SHADER_DATA.md)

Open [ShaderDataMovie.as](ShaderDataMovie.as). The movie uses standard
AS3 ByteArray writes to create a PBJ program in memory; no downloaded
or prebuilt shader, SWF or bitmap is needed.

1. `program()` writes the PBJ name, version and typed declarations.
2. `new Shader(bytes)` creates its ShaderData from the C decoder.
3. Read `data.gain.value[0]`, `data.bounds.type` and `data.image.channels`.
4. Replace the Array and texture input, then try a malformed byteCode.
   The previous data is still retained.
5. Assign new bytes, then assign the old data back.

For a source-built regression in a FlashVM test build, use the existing ASC
runner with a pinned local Ruffle checkout:

```sh
python3 flashVM/tests/fixtures/avm2/swf10/run_asc_trace.py \
    --runner build/flashvm_tests_avm2_timeline --ruffle /path/to/ruffle \
    --swf-version 10 flashVM/examples/actionscript/swf10_shader_data/ShaderDataMovie.as
```

[Expected trace](ShaderDataMovie.trace.txt). Both native execution modes
are checked. This example does not calculate pixels or call ShaderJob.

The final probes distinguish incomplete NAME/version records and the historical single-byte NOP (EOFError #2030) from empty or unknown input (ArgumentError #2004). Rejection leaves the old ShaderData intact.
