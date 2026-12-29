# Graphics device: first C ABI layer (R12)

[CPU reference backbuffer multisampling](GRAPHICS_MULTISAMPLE.md).

[Native AGAL1 programs (R14/R15)](GRAPHICS_PROGRAM.md).

[RGBA8 texture staging](GRAPHICS_TEXTURE.md). The buffers counter includes staging entries.

[Русский](GRAPHICS_DEVICE.ru.md) · [Tutorial](../examples/embedding/graphics_device/README.md)

## Purpose and architecture

The portable engine needs a window-system-independent graphics resource
contract. This layer does not replace the 2D compositor, Scene3D or the
OpenCL compute provider. It creates a separate native device and common
buffer registry; a future Context3D binding will own the device and submit
interpreter/JIT calls through the same C ABI.

```text
           future Context3D / AS3 / JIT
                        |
             common graphics C ABI
       limits, tokens, loss and restoration
                   /          \
             CPU reference   native backend
                               (mock so far)
```

This first slice supplies a memory-only CPU provider and an independent
native provider callback table. The device copies callbacks and takes
state ownership only on success. All operations run on one owner thread;
providers cannot re-enter the device or VM. A buffer token combines device
identity with a monotonically increasing number never reused during that
device's lifetime. Do not use any copy of a token after destroying the
device itself. Native GL objects never escape to the host/AVM2.

The logical budget includes two RGBA8 surfaces and buffer lengths, not
RSS, metadata or transient replacement allocation peaks. Operations cover
back clear, front publication, packed straight-alpha top-down readback,
synchronous buffer copying, finish, context loss and empty restoration.
Old tokens do not become valid again after loss. Configure and upload
callbacks must be transactional; this trusted provider contract is not
isolation against faulty native code.

## Batched submission

[submit](FVM_GRAPHICS_DEVICE_SUBMIT.md) accepts immutable
CLEAR/UPLOAD/PRESENT/FINISH records. Whole-batch validation precedes
execution; provider failure preserves the exact successful prefix.
Existing individual C APIs and native callbacks are reused.

## Pipeline state

A separately versioned ABI extension [create_with_pipeline](FVM_GRAPHICS_DEVICE_CREATE_WITH_PIPELINE.md)
adds provider state admission. Existing ABI v1 devices keep their operations
and return UNSUPPORTED for pipeline queries. [init](FVM_GRAPHICS_PIPELINE_INIT.md)
creates generic native defaults; [set](FVM_GRAPHICS_DEVICE_SET_PIPELINE.md)
validates every field and passes a canonical copy to the provider.
[get](FVM_GRAPHICS_DEVICE_GET_PIPELINE.md) observes only the last accepted
snapshot. Surface configure and context loss invalidate that snapshot.
CPU retains scalars but rejects depth because no attachment is implemented.
No drawing support is claimed; clear/present retain their full-surface behavior.

## R14 typed geometry buffers

[Typed creation](FVM_GRAPHICS_BUFFER_CREATE_TYPED.md) records immutable layout:
1–64 IEEE binary32 components per vertex (4 bytes each) or one uint16 per
index (2 bytes). The common device registry stores the dimensions, element
count and format without changing provider ABI.
[Element upload](FVM_GRAPHICS_BUFFER_UPLOAD_ELEMENTS.md) verifies exact
packed length and destination bounds before ordinary byte upload, with
little-endian data supplied by the owner. [Info](FVM_GRAPHICS_BUFFER_INFO.md)
copies the layout, including for legacy RAW buffers. Tests verify byte
copies, provider rollback, budget, foreign and expired handles.
[C90 tutorial](../examples/embedding/graphics_buffers/README.md).
Guest VertexBuffer3D, IndexBuffer3D and drawing are not connected in this slice.

## Not implemented yet

The initial [Stage3D CPU binding](AVM2_STAGE3D.md) uses this device for real clear/present/readback.
Shaders, physical GPUs, vertex/texture formats, pipeline drawing,
asynchronous submission and DisVM binding are not connected. The
independent mock tests the shared contract and rollback, not GPU
acceleration. Synchronization is owner-only; no render thread or guest
command queue yet. R12 remains open.

## Reference

- [fvm_graphics_device_config_init](FVM_GRAPHICS_DEVICE_CONFIG_INIT.md) — Initialize the device limits before creation.
- [fvm_graphics_device_create](FVM_GRAPHICS_DEVICE_CREATE.md) — Create an owner-thread graphics device with a native provider.
- [fvm_graphics_device_create_cpu](FVM_GRAPHICS_DEVICE_CREATE_CPU.md) — Create the deterministic memory-only reference device.
- [fvm_graphics_device_destroy](FVM_GRAPHICS_DEVICE_DESTROY.md) — Release buffers, surfaces, provider context and ownership.
- [fvm_graphics_device_info](FVM_GRAPHICS_DEVICE_INFO.md) — Observe published scalar state without provider calls.
- [fvm_graphics_device_configure](FVM_GRAPHICS_DEVICE_CONFIGURE.md) — Replace the back and front images atomically.
- [fvm_graphics_device_clear](FVM_GRAPHICS_DEVICE_CLEAR.md) — Clear the back image only.
- [fvm_graphics_device_present](FVM_GRAPHICS_DEVICE_PRESENT.md) — Publish the back image for readback.
- [fvm_graphics_device_readback](FVM_GRAPHICS_DEVICE_READBACK.md) — Copy the presented front surface into host memory.
- [fvm_graphics_buffer_create_typed](FVM_GRAPHICS_BUFFER_CREATE_TYPED.md) — Create a typed geometry buffer.
- [fvm_graphics_buffer_info](FVM_GRAPHICS_BUFFER_INFO.md) — Copy immutable layout.
- [fvm_graphics_buffer_upload_elements](FVM_GRAPHICS_BUFFER_UPLOAD_ELEMENTS.md) — Upload a whole-element range.
- [fvm_graphics_buffer_create](FVM_GRAPHICS_BUFFER_CREATE.md) — Create a zero-filled native buffer with a non-reused token.
- [fvm_graphics_buffer_upload](FVM_GRAPHICS_BUFFER_UPLOAD.md) — Copy a validated byte range into an existing buffer.
- [fvm_graphics_buffer_dispose](FVM_GRAPHICS_BUFFER_DISPOSE.md) — Release a same-device buffer once.
- [fvm_graphics_device_finish](FVM_GRAPHICS_DEVICE_FINISH.md) — Synchronize native provider work.
- [fvm_graphics_device_lose](FVM_GRAPHICS_DEVICE_LOSE.md) — Explicitly lose the context and invalidate all resources.
- [fvm_graphics_device_restore](FVM_GRAPHICS_DEVICE_RESTORE.md) — Restore an empty graphics context.
- [fvm_graphics_device_submit](FVM_GRAPHICS_DEVICE_SUBMIT.md) — Validate and execute a command batch.
- [fvm_graphics_pipeline_init](FVM_GRAPHICS_PIPELINE_INIT.md) — Initialize a generic native pipeline snapshot.
- [fvm_graphics_device_create_with_pipeline](FVM_GRAPHICS_DEVICE_CREATE_WITH_PIPELINE.md) — Create a device with a separate optional pipeline provider ABI.
- [fvm_graphics_device_set_pipeline](FVM_GRAPHICS_DEVICE_SET_PIPELINE.md) — Validate and publish a copied native pipeline state.
- [fvm_graphics_device_get_pipeline](FVM_GRAPHICS_DEVICE_GET_PIPELINE.md) — Copy the last accepted pipeline snapshot.
[Geometry reads and vertex attributes](GRAPHICS_VERTEX.md) · [fvm_graphics_program_run_bound_vertex](FVM_GRAPHICS_PROGRAM_RUN_BOUND_VERTEX.md).

[Indexed reference color draw](GRAPHICS_DRAW.md).

[AS3 color pipeline edits](AVM2_CONTEXT3D_PIPELINE.md). · [fvm_graphics_device_set_blend_factors](FVM_GRAPHICS_DEVICE_SET_BLEND_FACTORS.md).

With a selected [native texture scope](GRAPHICS_RENDER_TARGET.md), clear/draw, pipeline and depth/stencil address that target. Readback reads front; successful present and configure end the scope.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_graphics_buffer_create` | function | [include/flashvm/graphics_device.h:176](../include/flashvm/graphics_device.h#L176) |
| `fvm_graphics_buffer_create_typed` | function | [include/flashvm/graphics_buffer.h:56](../include/flashvm/graphics_buffer.h#L56) |
| `fvm_graphics_buffer_dispose` | function | [include/flashvm/graphics_device.h:187](../include/flashvm/graphics_device.h#L187) |
| `fvm_graphics_buffer_info` | function | [include/flashvm/graphics_buffer.h:83](../include/flashvm/graphics_buffer.h#L83) |
| `fvm_graphics_buffer_upload` | function | [include/flashvm/graphics_device.h:181](../include/flashvm/graphics_device.h#L181) |
| `fvm_graphics_buffer_upload_elements` | function | [include/flashvm/graphics_buffer.h:97](../include/flashvm/graphics_buffer.h#L97) |
| `fvm_graphics_device_clear` | function | [include/flashvm/graphics_device.h:161](../include/flashvm/graphics_device.h#L161) |
| `fvm_graphics_device_config_init` | function | [include/flashvm/graphics_device.h:115](../include/flashvm/graphics_device.h#L115) |
| `fvm_graphics_device_configure` | function | [include/flashvm/graphics_device.h:155](../include/flashvm/graphics_device.h#L155) |
| `fvm_graphics_device_create` | function | [include/flashvm/graphics_device.h:124](../include/flashvm/graphics_device.h#L124) |
| `fvm_graphics_device_create_cpu` | function | [include/flashvm/graphics_device.h:130](../include/flashvm/graphics_device.h#L130) |
| `fvm_graphics_device_create_with_pipeline` | function | [include/flashvm/graphics_device.h:380](../include/flashvm/graphics_device.h#L380) |
| `fvm_graphics_device_destroy` | function | [include/flashvm/graphics_device.h:136](../include/flashvm/graphics_device.h#L136) |
| `fvm_graphics_device_finish` | function | [include/flashvm/graphics_device.h:192](../include/flashvm/graphics_device.h#L192) |
| `fvm_graphics_device_get_pipeline` | function | [include/flashvm/graphics_device.h:397](../include/flashvm/graphics_device.h#L397) |
| `fvm_graphics_device_info` | function | [include/flashvm/graphics_device.h:141](../include/flashvm/graphics_device.h#L141) |
| `fvm_graphics_device_lose` | function | [include/flashvm/graphics_device.h:197](../include/flashvm/graphics_device.h#L197) |
| `fvm_graphics_device_present` | function | [include/flashvm/graphics_device.h:166](../include/flashvm/graphics_device.h#L166) |
| `fvm_graphics_device_readback` | function | [include/flashvm/graphics_device.h:171](../include/flashvm/graphics_device.h#L171) |
| `fvm_graphics_device_restore` | function | [include/flashvm/graphics_device.h:202](../include/flashvm/graphics_device.h#L202) |
| `fvm_graphics_device_set_blend_factors` | function | [include/flashvm/graphics_device.h:412](../include/flashvm/graphics_device.h#L412) |
| `fvm_graphics_device_set_pipeline` | function | [include/flashvm/graphics_device.h:389](../include/flashvm/graphics_device.h#L389) |
| `fvm_graphics_device_submit` | function | [include/flashvm/graphics_device.h:258](../include/flashvm/graphics_device.h#L258) |
| `fvm_graphics_pipeline_init` | function | [include/flashvm/graphics_device.h:372](../include/flashvm/graphics_device.h#L372) |
| `fvm_graphics_program_run_bound_vertex` | function | [include/flashvm/graphics_vertex.h:120](../include/flashvm/graphics_vertex.h#L120) |
<!-- source-links:end -->
