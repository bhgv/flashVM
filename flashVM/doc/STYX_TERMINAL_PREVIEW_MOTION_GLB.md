# StyxTerminal.previewMotionGLB

[Русский](STYX_TERMINAL_PREVIEW_MOTION_GLB.ru.md)

```as3
var port:* = StyxTerminal;
var clip:* = port.previewMotionGLB(bitmap, payload, 0);
```

Use flashvm.StyxTerminal in the paired IDE root with FVM_BUILD_MODELIO=ON. Supply a live owner-local BitmapData, standard Base64 of a complete trusted GLB 2.0 in payload and an integer zero-based index. [previewModelGLB](STYX_TERMINAL_PREVIEW_MODEL_GLB.md) describes the caller restrictions. The method is synchronous with no file reads or mesh changes. See [ModelIO](../../common/modelio/doc/modelio_gltf_decode_motion.md) for admission limits.

The first three numbers in the array give clip, joint and key counts. Name and parent index pairs follow in palette order. Each frame has a timestamp in seconds from animation time zero and seven numbers per joint, local XYZ followed by quaternion XYZW. For LINEAR-only clips the array ends here. If any channel uses STEP, the array ends with one extra integer per joint in palette order. Bit 0 holds translation and bit 1 holds rotation until the next exact key. These bits apply between all samples. Both paths use the union of channel times including zero. Unsupported data, a bad index or decoder budget refusal returns zero. VM resource limits may interrupt the call. The [viewer](../../ide/tutorials/viewer-motion.md) requires matching case-sensitive names, parents, joint order, axes and scale.

[IDE](../../ide/tests/check_viewer_motion.py) `--glb --sample red-fox --format glb --next-glb`
