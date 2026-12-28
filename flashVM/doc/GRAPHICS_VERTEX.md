# Vertex attributes and reference execution (R16)

[Русский](GRAPHICS_VERTEX.ru.md) · [Device](GRAPHICS_DEVICE.md) · [AGAL](GRAPHICS_PROGRAM.md) · [Tutorial](../examples/embedding/graphics_buffers/README.md)

The common device records eight weak vertex slots independent of the provider.
The owner uploads typed geometry once, binds offsets in words, and may copy
selected attribute lanes into the same inputs used by the AGAL evaluator.
The optional geometry table reads the existing provider storage; no full
CPU shadow copy or ABI v1 change is needed. A shader's validated attribute mask,
not a caller guess, drives bound vertex invocation. CPU is the reference
provider; a renderer may later consume the bindings directly on a GPU.

The example uploads an original triangle and reads vertex 2 via its uint16
index. This example does not draw; the separate color draw API iterates indices, clips and rasterizes with optional depth/stencil and [texture sampling](GRAPHICS_AGAL_TEXTURE.md). AS3 setVertexBufferAt now uses the same native slots.
The native packed byte order is an explicit contract,
not verified Adobe behavior. Existing providers without the extension retain
bindings but cannot read nonempty data; no implicit CPU fallback.

## API

- [fvm_graphics_device_create_with_geometry](FVM_GRAPHICS_DEVICE_CREATE_WITH_GEOMETRY.md)
- [fvm_graphics_buffer_read_elements](FVM_GRAPHICS_BUFFER_READ_ELEMENTS.md)
- [fvm_graphics_vertex_bind](FVM_GRAPHICS_VERTEX_BIND.md)
- [fvm_graphics_vertex_get_binding](FVM_GRAPHICS_VERTEX_GET_BINDING.md)
- [fvm_graphics_vertex_read](FVM_GRAPHICS_VERTEX_READ.md)
- [fvm_graphics_program_run_bound_vertex](FVM_GRAPHICS_PROGRAM_RUN_BOUND_VERTEX.md)
[AS3 vertex attributes](AVM2_CONTEXT3D_SET_VERTEX_BUFFER.md) · [Context3DVertexBufferFormat](AVM2_CONTEXT3D_VERTEX_FORMAT.md).

[Indexed reference color draw](GRAPHICS_DRAW.md).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_graphics_buffer_read_elements` | function | [include/flashvm/graphics_vertex.h:54](../include/flashvm/graphics_vertex.h#L54) |
| `fvm_graphics_device_create_with_geometry` | function | [include/flashvm/graphics_vertex.h:40](../include/flashvm/graphics_vertex.h#L40) |
| `fvm_graphics_program_run_bound_vertex` | function | [include/flashvm/graphics_vertex.h:120](../include/flashvm/graphics_vertex.h#L120) |
| `fvm_graphics_vertex_bind` | function | [include/flashvm/graphics_vertex.h:88](../include/flashvm/graphics_vertex.h#L88) |
| `fvm_graphics_vertex_get_binding` | function | [include/flashvm/graphics_vertex.h:94](../include/flashvm/graphics_vertex.h#L94) |
| `fvm_graphics_vertex_read` | function | [include/flashvm/graphics_vertex.h:110](../include/flashvm/graphics_vertex.h#L110) |
<!-- source-links:end -->
