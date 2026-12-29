# fvm_graphics_program_glsl

[Русский](FVM_GRAPHICS_PROGRAM_GLSL.ru.md) · [Concept](GRAPHICS_PROGRAM.md) · [Tutorial](../examples/embedding/graphics_program/README.md)

Emit GLSL from the already admitted immutable program pair. The same
intermediate plan drives CPU evaluation and source lowering.

## Syntax

```c
#include <flashvm/graphics_program.h>
FVM_Result fvm_graphics_program_glsl(FVM_GraphicsDevice *device,
    FVM_GraphicsHandle handle, FVM_GraphicsShaderStage stage,
    FVM_GraphicsShaderDialect dialect, char *text, size_t capacity,
    size_t *required);
```

- `device`, `handle`: live program owned by the device.
- `stage`: [FVM_GRAPHICS_SHADER_VERTEX](../include/flashvm/graphics_program.h#L27) or [FVM_GRAPHICS_SHADER_FRAGMENT](../include/flashvm/graphics_program.h#L28).
- `dialect`: [FVM_GRAPHICS_GLSL_120](../include/flashvm/graphics_program.h#L229) or [FVM_GRAPHICS_ESSL_100](../include/flashvm/graphics_program.h#L230), not an
  assertion that a particular provider supports that profile.
- `text`: caller-owned output buffer, or null for a size query.
- `capacity`: available bytes; zero when text is null.
- `required`: non-null, writable byte count including terminating NUL.
  Do not overlap this storage with text.

[FVM_OK](../include/flashvm/flashvm.h#L44) returns the exact size on a query or emits complete NUL-terminated
text. [FVM_OUT_OF_MEMORY](../include/flashvm/flashvm.h#L46) for insufficient non-null buffer: required is set,
text unchanged. [FVM_ERROR](../include/flashvm/flashvm.h#L45) for empty program. [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) for
invalid handle, stage, dialect, required or null-text/nonzero capacity.
Other errors leave both outputs unchanged.

No allocation, compiler, driver, GPU, texture sampling or rasterization.
Only the owner thread invokes this operation, synchronously. Text becomes
owned solely by its caller and does not change if the program is replaced.
Available in native C API v0.2690.

Since v0.2725, relative vertex vc uses uniform array `fvm_vc[128]` for all
vertex constants in that plan. Direct-only names are unchanged. See
[relative addressing and GPU constraints](GRAPHICS_PROGRAM.md).

## Example

```c
size_t bytes;
char *shader;
if (fvm_graphics_program_glsl(device, program, FVM_GRAPHICS_SHADER_FRAGMENT,
        FVM_GRAPHICS_ESSL_100, NULL, 0, &bytes) == FVM_OK)
{
    shader = (char *)malloc(bytes);
    if (shader)
    {
        if (fvm_graphics_program_glsl(device, program, FVM_GRAPHICS_SHADER_FRAGMENT,
                FVM_GRAPHICS_ESSL_100, shader, bytes, &bytes) == FVM_OK)
        {
            puts(shader);
        }
        free(shader);
    }
}
```

The caller must avoid concurrent upload between size query and emission
or repeat the size query after an insufficient-buffer result.
The full [tutorial](../examples/embedding/graphics_program/README.md)
creates the program first. See the [provider architecture](GRAPHICS_BACKEND_CHOICES.md).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_ERROR` | enum constant | [include/flashvm/flashvm.h:45](../include/flashvm/flashvm.h#L45) |
| `FVM_GRAPHICS_ESSL_100` | enum constant | [include/flashvm/graphics_program.h:230](../include/flashvm/graphics_program.h#L230) |
| `FVM_GRAPHICS_GLSL_120` | enum constant | [include/flashvm/graphics_program.h:229](../include/flashvm/graphics_program.h#L229) |
| `fvm_graphics_program_glsl` | function | [include/flashvm/graphics_program.h:243](../include/flashvm/graphics_program.h#L243) |
| `FVM_GRAPHICS_SHADER_FRAGMENT` | enum constant | [include/flashvm/graphics_program.h:28](../include/flashvm/graphics_program.h#L28) |
| `FVM_GRAPHICS_SHADER_VERTEX` | enum constant | [include/flashvm/graphics_program.h:27](../include/flashvm/graphics_program.h#L27) |
| `FVM_GraphicsDevice` | struct | [src/capi/graphics_device_internal.h:78](../src/capi/graphics_device_internal.h#L78) |
| `FVM_GraphicsHandle` | struct | [include/flashvm/graphics_device.h:23](../include/flashvm/graphics_device.h#L23) |
| `FVM_GraphicsShaderDialect` | enum | [include/flashvm/graphics_program.h:227](../include/flashvm/graphics_program.h#L227) |
| `FVM_GraphicsShaderStage` | enum | [include/flashvm/graphics_program.h:25](../include/flashvm/graphics_program.h#L25) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_OUT_OF_MEMORY` | enum constant | [include/flashvm/flashvm.h:46](../include/flashvm/flashvm.h#L46) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
