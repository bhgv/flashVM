# Texture / CubeTexture.uploadCompressedTextureFromByteArray

[Русский](AVM2_TEXTURE_UPLOAD_COMPRESSED_TEXTURE_FROM_BYTE_ARRAY.ru.md)

```actionscript
texture.uploadCompressedTextureFromByteArray(data:ByteArray,
    byteArrayOffset:uint, async:Boolean = false):void
```

SWF13/FP11.0 owner-thread call. Create the texture with Context3DTextureFormat.COMPRESSED or (since SWF17/FP11.4) [COMPRESSED_ALPHA](AVM2_CONTEXT3D_TEXTURE_FORMAT.md), and optimizeForRenderToTexture=false. data is a live ByteArray; byteArrayOffset is the absolute offset of legacy raw ATF tag 3 (complete DXT1, ETC1 or PVRTC1) in the accessible range, or raw ATF tag 5 (complete DXT5, dual ETC1 or PVRTC1 RGBA) for COMPRESSED_ALPHA. Format and caller admission must match. position and endian remain unchanged. Base dimensions, faces and mip count are checked; a shorter chain preserves the destination mip tail. Input, decoding and full temporary copy are charged to the work budget before admission.

- async=false (default): decode and publish before returning, without a ready event.
- async=true: copy only the admitted ATF prefix, then return without waiting for decoding. The native worker owns only bytes and decoded RGBA, never the ByteArray, managed texture or device. The owner retains Texture/CubeTexture through a managed Context3D edge until completion or cancellation. The old pixels remain visible until one atomic publication. Register Event.TEXTURE_READY ("textureReady") on the texture before submission; it is a nonbubbling Event after successful owner publication.
- A framing/type/range error occurs synchronously even with async=true. A late decoder/provider failure preserves previous pixels and dispatches a nonbubbling ErrorEvent.ERROR ("error") instead of textureReady. This is the FlashVM baseline failure contract, not an Adobe-oracle claim.
- At most one compressed upload per texture can be outstanding, including undrained results; additional synchronous or asynchronous uploads to that token raise ArgumentError. Up to 32 jobs per Context3D; aggregate exact encoded-prefix plus decoded-RGBA reservation bounded by min(ByteArray limit, 256 MiB). Separate publication scratch is bounded by the charged destination layout/ByteArray limit. Exhausted admission returns OUT_OF_MEMORY through the VM; no queued root remains on rejection.
- The embedding host services [render boundaries](FVM_STAGE_PREPARE_RENDER.md) while updates are requested. At most one result per live plane per boundary, FIFO within each device. The worker does not call or wake the VM; pending work rearms an update. Disposing a texture cancels its job; context loss/disposal/reload cancels all jobs and suppresses their notifications (native queue destruction may join one active decode). A callback may dispose or recreate the context safely.

TypeError: wrong source; RangeError: out-of-range offset; ArgumentError: malformed/unsupported format, incompatible texture or pending upload; Error: disposed texture/context. Budget exhaustion may stop the VM operation. [Progressive mip residency](AVM2_STAGE3D_STREAMING.md) records published levels. No guest sparse upload, JPEG XR/LZMA or GPU compressed storage/transfer. [ATF v2 for SWF21+](AVM2_STAGE3D_ATF_V2.md) wired in 0.2773: both raw 2D formats, effective FP11.8. [ATF v3](SWF29_SUBSET.md#targets) requires FP18/SWF29. Versioned cubes and callers below the corresponding threshold are rejected before enqueue.

Example:

```actionscript
texture.addEventListener(Event.TEXTURE_READY, function(event:Event):void {
    trace("texture published");
});
texture.addEventListener(ErrorEvent.ERROR, function(event:ErrorEvent):void {
    trace(event.text);
});
texture.uploadCompressedTextureFromByteArray(data, offset, true);
```

[Native synchronous API](FVM_GRAPHICS_TEXTURE_UPLOAD_ATF.md) · [Native queue](FVM_GRAPHICS_ATF_QUEUE_CREATE.md) · [Stage3D](AVM2_STAGE3D_TEXTURES.md) · [AS3 example](../examples/actionscript/swf13_stage3d_atf/README.md) · [Self-contained SWF13 owner/GC/event regression](../tests/avm2_stage3d_atf_async.cpp). · [SWF17 alpha ABC test](../tests/avm2_stage3d_atf_alpha.cpp).
