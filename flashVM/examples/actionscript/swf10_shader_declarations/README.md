# PBJ declaration compatibility: last output

[Русский](README.ru.md) · [Example catalog](../../README.md) · [ShaderData](../../../doc/AVM2_SWF10_SHADER_DATA.md) · [ShaderJob](../../../doc/AVM2_SWF10_SHADER_JOB.md)

[ShaderDeclarationsMovie.as](ShaderDeclarationsMovie.as) independently
writes PBJ headers, declarations and LOAD instructions to ByteArray, so a
clean checkout needs no PBJ, ABC, SWF or image binary. The historical tests
for qualifier and multiple output semantics inspired the cases, not the
source code. The goal is to inspect header-only declarations separately
from execution and use the same validated plan for raw and bitmap targets.

## Run

Build the timeline runner using the existing native test profile and use
a local pinned Ruffle checkout for the source-built ASC imports:

```sh
python3 flashVM/tests/fixtures/avm2/swf10/run_asc_trace.py \
    --runner build/flashvm_tests_avm2_timeline --ruffle /path/to/ruffle \
    --swf-version 10 flashVM/examples/actionscript/swf10_shader_declarations/ShaderDeclarationsMovie.as
```

The runner compiles with and without ASC optimization and compares both
interpreter and actual native JIT output against
[the expected trace](ShaderDeclarationsMovie.trace.txt).

## Follow the program

1. header and parameter construct typed records with names and masks.
   checkQualifiers probes all 256 qualifier bytes twice. Without a fixed
   output only 2 succeeds; with a fixed output all other values expose an
   input descriptor with ordinal zero. The earlier output remains hidden.
2. multiple declares three float outputs at registers 9, 5 and 3. LOAD
   fills each with distinct values. The last output determines the target
   arity, not the register address or the other declared outputs.
3. checkJobs first executes to one BitmapData pixel, disposes that target,
   then executes to a Vector of two scalar samples. The raw target contains
   0.25 twice and the opaque pixel has straight ARGB ff4080bf.
4. Attempt to replace Shader.byteCode with a well-framed input-only
   program; expect ArgumentError #2004 and the same prior ShaderData object.

| API | Role and ownership |
| --- | --- |
| [ShaderData](../../../doc/AVM2_SWF10_SHADER_DATA.md) | Copies input bytecode; exposes managed parameter descriptors. No output causes an error before publication. |
| [ShaderJob](../../../doc/AVM2_SWF10_SHADER_JOB.md) | Synchronous shared native plan; publishes only completed target data. |
| [fvm_pbj_parameter_info](../../../doc/FVM_PBJ_PARAMETER_INFO.md) | Shared native descriptor interpretation, borrowed name. |
| [fvm_pbj_last_output](../../../doc/FVM_PBJ_LAST_OUTPUT.md) | Last output query, no allocation; requires live program. |

The finite CPU profile still rejects overlapping claims, invalid banks,
unsupported matrix/integer outputs and uninitialized temporary reads.
Selected output cells start at zero at each sample in the AS3 profile.
Earlier outputs are internal registers, not multiple published render targets.
See [control and initialization](../swf10_shader_control/README.md) and
[cooperative ShaderJob](../swf10_shader_async/README.md). No GPU acceptance is claimed.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_pbj_last_output` | function | [include/flashvm/pbj_info.h:133](../../../include/flashvm/pbj_info.h#L133) |
| `fvm_pbj_parameter_info` | function | [include/flashvm/pbj_info.h:119](../../../include/flashvm/pbj_info.h#L119) |
<!-- source-links:end -->
