# Shared ByteArray: native consumers (R23)

[Русский](AVM2_BYTE_ARRAY_NATIVE_CONSUMERS.ru.md) ·
[Shared storage](AVM2_BYTE_ARRAY_SHAREABLE.md) ·
[Codecs](AVM2_BYTE_ARRAY_SHARED_CODECS.md) · [Roadmap](SWF13_3D_ROADMAP.md)

Since 0.2769, these public APIs accept an already shareable ByteArray
and do not prevent an admitted local input from becoming shareable later.
The existing version, policy, resource and execution-work gates still apply.

| Consumer | Access and lifetime |
|---|---|
| Loader.loadBytes, WorkerDomain.createWorker | Copy the visible SWF before decoding, queuing or running it. The new loader/worker owns the independent image. |
| VertexBuffer3D / IndexBuffer3D.uploadFromByteArray | Copy only the requested absolute byte range; native geometry validation and upload use the copy. |
| Texture / CubeTexture.uploadFromByteArray | Copy the exact mip/face range; convert from BGRA in detached storage. |
| Program3D.upload | Capture each visible AGAL input at offset zero, bounded by the shader wire size and the combined caller ByteArray limit. |
| Texture.uploadCompressedTextureFromByteArray | Probe ATF framing and copy the declared container under one read scope; both synchronous decode and deferred jobs operate on that copy. |
| ShaderData and ShaderInput | Own a private bytecode copy; extract the required little-endian float texture cells under a scoped read. |
| SampleDataEvent.data / Sound.extract | The dynamic audio consumer captures a bounded frame range before decoding and passing PCM to the host. Sound.extract writes the requested PCM at the facade cursor, preserving the existing suffix. |
| ShaderJob ByteArray output | Stage the encoded output before publication; under the write lock update its prefix, grow if needed, preserve the current suffix and cursor. |
| SoundMixer.computeSpectrum | Publish the complete 512-float result under a write scope; reset the cursor on success. |

## Storage and failures

The arena mutex protects native byte access, length validation and publication.
No guest callback, host graphics/audio provider, GC or guest coercion runs
under this mutex. Detached ranges are limited by the caller's ByteArray limit
and charged to execution work; writes recheck the living domainMemory floor
and arena capacity. Failure to allocate or resize does not replace existing
storage. Asynchronous operations do not retain borrowed arena pointers.
A later edit to an input cannot alter a captured range. Multiple input
snapshots are independent, not a transaction across two buffers.
Explicit output writes are not conditional compression transforms:
the prefix operations preserve the current suffix; computeSpectrum replaces
the result. This is a bounded FlashVM policy; exact historical Adobe semantics,
other API surfaces and cross-platform acceptance remain open.

The local-only accessor is still used for genuinely private buffers, not for
these public inputs. URLLoader's binary result can become shareable after
the job publishes it; its in-flight source buffer is private.

## Regression

[Worker and Loader guest SWF](../tests/avm2_shared_byte_array.cpp) mutates the
source after submission; the accepted image runs. [ATF alpha](../tests/avm2_stage3d_atf_alpha.cpp)
covers synchronous and deferred readback after mutation.
[Shader grid](../tests/avm2_shader_grid_execution.cpp) checks detached code and
texture input, and [ShaderJob](../tests/avm2_shader_job_async.cpp) tests a suffix
changed before async publication. [Guest audio](../tests/avm2_shared_byte_array_codecs.cpp)
compares shared and local PCM and deterministic spectrum bytes. These are
headless native regressions, not physical GPU/audio-device acceptance.

[Snapshot and publication](../src/avm2/byte_array_shared_snapshot.cpp) ·
[Scoped interface](../src/avm2/byte_array_shared.hpp) ·
[ATF](../src/avm2/stage3d_atf.cpp) · [AGAL](../src/avm2/stage3d_programs.cpp) ·
[ShaderJob](../src/avm2/shader_job_run.cpp) · [Sound](../src/avm2/library_sound_extract.cpp).
