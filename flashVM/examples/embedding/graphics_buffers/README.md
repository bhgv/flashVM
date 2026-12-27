# Typed geometry buffers in C90

[Русский](README.ru.md) · [Device ABI](../../../doc/GRAPHICS_DEVICE.md) · [Typed buffer API](../../../doc/FVM_GRAPHICS_BUFFER_CREATE_TYPED.md)

[main.c](main.c) describes an original triangle with three two-component
vertices and three indices. No shader, GPU, draw call or window is required.
The sample demonstrates the payload path shared with the future AS3
VertexBuffer3D and IndexBuffer3D.

From an existing FlashVM CMake 3.10 build with examples enabled:

```sh
cmake --build . --target flashvm_examples_embedding_graphics_buffers_main
./flashvm_examples_embedding_graphics_buffers_main
```

Expected:

```text
vertex 3 x 2, 24 bytes
index 3, 6 bytes
va0 = (0, 1, 0, 1)
disposed: 0 bytes
```

1. The source positions contain exactly 6 IEEE binary32 components in
   little-endian order: (-1,-1), (1,-1), (0,1). The indices are packed uint16
   values 0, 1, 2. Using explicit bytes avoids host float endianness assumptions.
2. Initialize the default device budget and create the CPU provider.
3. [Create typed buffers](../../../doc/FVM_GRAPHICS_BUFFER_CREATE_TYPED.md)
   with immutable element layouts. A vertex occupies 8 bytes; an index 2 bytes.
4. [Upload](../../../doc/FVM_GRAPHICS_BUFFER_UPLOAD_ELEMENTS.md) entire ranges
   starting at element 0; exact byte lengths and destination bounds are checked
   before any provider callback. The device copies data synchronously.
5. [Info](../../../doc/FVM_GRAPHICS_BUFFER_INFO.md) reports layout without
   exposing the provider handle. Dispose both resources and verify the logical
   byte count returns to zero. Destroy the device on all exits.

The independent mock in [graphics_device.c](../../../tests/graphics_device.c)
and [typed fixture](../../../tests/graphics_buffer_typed_fixture.inc) verifies
exact byte copies, provider failure rollback, raw-buffer compatibility, loss
and stale handles. Drawing and AS3 bindings are separate work.

## Read the bound geometry

After upload, use [vertex_bind](../../../doc/FVM_GRAPHICS_VERTEX_BIND.md) to
interpret the two-word stride as va0.xy. [buffer_read_elements](../../../doc/FVM_GRAPHICS_BUFFER_READ_ELEMENTS.md)
copies index 2 (two little-endian bytes). Decode it to vertex 2 and
[vertex_read](../../../doc/FVM_GRAPHICS_VERTEX_READ.md) fetches va0 only
(mask 1): the resulting float4 is (0,1,0,1). Disposing the buffer clears the weak
binding. A provider with no read extension returns UNSUPPORTED, rather than
silently allocating a mirror. See [bound program invocation](../../../doc/FVM_GRAPHICS_PROGRAM_RUN_BOUND_VERTEX.md)
for feeding these vertices into a selected AGAL program.
