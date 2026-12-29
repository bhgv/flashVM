# Native AGAL1 program pairs (R14/R15)

[Русский](GRAPHICS_PROGRAM.ru.md) · [Device](GRAPHICS_DEVICE.md) · [Tutorial](../examples/embedding/graphics_program/README.md)

A program is an owner-thread resource in the same bounded token table as
vertex/index buffers and staging textures. The C interface is shared by the AS3 Program3D binding, the two AVM2
execution engines and future DisVM hosts or independent renderers.

R26: [Native AGAL2 admission](GRAPHICS_AGAL2.md) — Explicit native API flag, 26 temporaries, CPU and GLSL/ESSL; 162 version/index cases, 52 uninitialized-lane refusals, Mesa pixel oracle. Other limits and Standard unchanged.

## Architecture and admitted subset

The 7-byte AGAL1 header declares version and vertex/fragment stage; each
instruction is exactly 24 bytes. Decode explicit little-endian fields into
an exactly sized, typed intermediate plan. Admit 1–200 instructions per stage.
Require valid direct or supported relative sources, initialized temporary lanes, legal destination
banks and a fully written output. Check each swizzle and the fragment's
varying reads against the vertex's written lanes. Do not retain caller
byte arrays. A rejected upload leaves the previous pair intact.

Supported direct operations: mov, add, sub, mul, div, rcp, min, max,
frc, sqt, rsq, pow, log, exp, nrm, sin, cos, crs, dp3, dp4, abs,
neg, sat, m33, m44, m34, kil, tex, sge, slt, sgn, seq, sne.
The xyz results of nrm, crs, m33 and m34 must not write w.
Matrix sources are consecutive constants, direct or relative; only selected rows
are read. kil is fragment-only. Vertex banks: 8 attributes, 128 constants,
8 temporaries, 8 varying outputs and op. Fragment banks: 28 constants,
8 temporaries, 8 varying inputs and oc. No output register reads.

CPU evaluation uses binary32 registers and double intermediates.
Read only selected source lanes, copy result lanes after all operands have
been evaluated, reject undefined domains, nonfinite reads and overflow.
It is a finite reference, not a claim of bit-identical GPU precision.
Fragment discard returns an explicit flag and zero outputs. Input and
output are exact-size caller records, with no allocation in an invocation.

Since 0.2802 the header is charged before upload; successful upload charges the exact two decoded arrays as well.
Replacement preflights the final device budget and temporarily allocates one additional bounded scratch pair. See [AGAL2 storage](GRAPHICS_AGAL2.md#tokens-02802).
The logical budget excludes allocator metadata and transient scratch.
Program storage occupies a resource slot without provider buffer operations; tex execution reads bound texture payloads.
Loss/disposal frees them; restoration does not revive tokens. Neither
shader source nor native provider handles escape the ABI.

## Relative vertex constants (R15, v0.2725)

The AGAL1 indirect source subset admits `vc[vaN.component+offset]` and
`vc[vtN.component+offset]`, including a signed 8-bit displacement,
independent result swizzle and matrix row addition. The index lane must
be initialized and attributes used only as indices still require binding.
The [original AGAL operand layout](https://github.com/adobe/glsl2agal/blob/master/agalassembler/agal.h)
specifies index bank, component, displacement and indirect flag.
Reserved bits, other index banks, indirect non-vc sources and fragment
indirection are rejected. The CPU reference truncates the selected finite
float toward zero before adding displacement and matrix row; only addresses
0–127 are accepted. Invalid reads fail without publishing outputs.
Historical runtime parity for invalid/fractional addresses is not certified.

## GLSL source lowering

The common validated plan emits GLSL 1.20 and ESSL 1.00 without allocation.
Names: `fvm_vaN` attributes, `fvm_vcN`/`fvm_fcN` direct constants,
`fvm_vN` varying; only used registers are declared for direct-only plans.
Relative vertex plans use `fvm_vc[128]` for **both** direct and indirect
constants and a guarded lookup returning zero on invalid index (CPU rejects
the invocation instead). A backend must check vertex uniform capacity and
dynamic indexing support. ES varyings are
mediump on both sides; fragment highp when available, otherwise mediump.
A temporary vec4 preserves aliasing, writes respect masks, kill is discard.
Outputs gl_Position/gl_FragColor have no clip-Z or color conversion.
Driver behavior on undefined domains and precision is not guaranteed.
Software Mesa compiled every admitted expression in both dialects and
rendered a triangle pixel; this is not provider integration.

## Context-owned binding and constants

The device now stores a weak selected program token, 128 vertex float4
constants and 28 fragment float4 constants. This fixed context state is
part of the device allocation (not a resource in the dynamic byte budget).
The banks are distinct and initialized to zero. A complete constant
update is validated before copying; reupload and binding changes do not
erase either bank. Release of a selected program clears the token;
loss clears both banks and the binding. Bound CPU evaluation uses the
same decoder/evaluator as explicit evaluation, with the device bank and
caller attributes/varyings. [AS3 program selection and vector/matrix constants](AVM2_STAGE3D_PROGRAMS.md) now use this state. The separate reference draw consumes this state; GPU backend binding remains open.

## API

| Function | Responsibility |
| --- | --- |
| [fvm_graphics_program_create](FVM_GRAPHICS_PROGRAM_CREATE.md) | Create empty resource. |
| [fvm_graphics_program_upload](FVM_GRAPHICS_PROGRAM_UPLOAD.md) | Decode and link atomically. |
| [fvm_graphics_program_run](FVM_GRAPHICS_PROGRAM_RUN.md) | Evaluate a selected stage. |
| [fvm_graphics_program_dispose](FVM_GRAPHICS_PROGRAM_DISPOSE.md) | Release a token. |
| [fvm_graphics_program_glsl](FVM_GRAPHICS_PROGRAM_GLSL.md) | Emit GLSL text. |
| [fvm_graphics_program_bind](FVM_GRAPHICS_PROGRAM_BIND.md) | Select or unbind the live program. |
| [fvm_graphics_program_get_bound](FVM_GRAPHICS_PROGRAM_GET_BOUND.md) | Read the selected token. |
| [fvm_graphics_program_set_constants](FVM_GRAPHICS_PROGRAM_SET_CONSTANTS.md) | Copy consecutive register values. |
| [fvm_graphics_program_run_bound](FVM_GRAPHICS_PROGRAM_RUN_BOUND.md) | Evaluate the selected plan with the device bank. |

Tests generate wire records from source recipes. They cover all listed
opcodes, matrix rows, masks/swizzle, temporary aliasing, linking, malformed
input, rejected replacement, undefined arithmetic, discard and loss.
[AGAL tex and texture slots](GRAPHICS_AGAL_TEXTURE.md) are implemented for RGBA/DXT1/DXT5 with expanded RGBA8 storage. Automatic reference LOD and the relative vc subset are supported. Full historical validation, other source banks and physical GPU submission remain open.
The current execution is independent of window systems and graphics SDKs.
[Geometry reads and vertex attributes](GRAPHICS_VERTEX.md) · [fvm_graphics_program_run_bound_vertex](FVM_GRAPHICS_PROGRAM_RUN_BOUND_VERTEX.md).

[Indexed reference color draw](GRAPHICS_DRAW.md).

[Sampler state query](FVM_GRAPHICS_PROGRAM_SAMPLER.md) · [AGAL texture instruction](GRAPHICS_AGAL_TEXTURE.md).


0.2799: [AGAL2 extended fc bank](GRAPHICS_AGAL2.md#fc-02799) — 64 fragment constants, explicit C API write, legacy 28 ceiling, CPU/raster/GLSL; 130 cases, matrices, rollback and context loss. Standard still not advertised.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_graphics_program_bind` | function | [include/flashvm/graphics_program.h:160](../include/flashvm/graphics_program.h#L160) |
| `fvm_graphics_program_create` | function | [include/flashvm/graphics_program.h:58](../include/flashvm/graphics_program.h#L58) |
| `fvm_graphics_program_dispose` | function | [include/flashvm/graphics_program.h:150](../include/flashvm/graphics_program.h#L150) |
| `fvm_graphics_program_get_bound` | function | [include/flashvm/graphics_program.h:166](../include/flashvm/graphics_program.h#L166) |
| `fvm_graphics_program_glsl` | function | [include/flashvm/graphics_program.h:243](../include/flashvm/graphics_program.h#L243) |
| `fvm_graphics_program_run` | function | [include/flashvm/graphics_program.h:122](../include/flashvm/graphics_program.h#L122) |
| `fvm_graphics_program_run_bound` | function | [include/flashvm/graphics_program.h:201](../include/flashvm/graphics_program.h#L201) |
| `fvm_graphics_program_run_bound_vertex` | function | [include/flashvm/graphics_vertex.h:120](../include/flashvm/graphics_vertex.h#L120) |
| `fvm_graphics_program_set_constants` | function | [include/flashvm/graphics_program.h:179](../include/flashvm/graphics_program.h#L179) |
| `fvm_graphics_program_upload` | function | [include/flashvm/graphics_program.h:70](../include/flashvm/graphics_program.h#L70) |
<!-- source-links:end -->
