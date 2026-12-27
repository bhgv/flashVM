# Context3DVertexBufferFormat

[Русский](AVM2_CONTEXT3D_VERTEX_FORMAT.ru.md) · [setVertexBufferAt](AVM2_CONTEXT3D_SET_VERTEX_BUFFER.md)

The FP11.0 / SWF13 constants class `flash.display3D.Context3DVertexBufferFormat`
exposes immutable String values:

| Constant | Value | Words per attribute |
| --- | --- | --- |
| FLOAT_1 | float1 | 1 |
| FLOAT_2 | float2 | 2 |
| FLOAT_3 | float3 | 3 |
| FLOAT_4 | float4 | 4 |
| BYTES_4 | bytes4 | 1 |

The first four formats use IEEE binary32; the last interprets one packed
word as four normalized bytes. Use [setVertexBufferAt](AVM2_CONTEXT3D_SET_VERTEX_BUFFER.md)
to choose the format for one slot, not to change the vertex buffer's layout.
Direct construction is rejected. See [native attribute reads](FVM_GRAPHICS_VERTEX_READ.md)
for the current convention, not a claim of Adobe GPU equivalence.
