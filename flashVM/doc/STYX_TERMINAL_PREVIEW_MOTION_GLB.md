# StyxTerminal.previewMotionGLB

**0.3120.** The payload may also be literal glTF JSON with [one embedded buffer](../../common/modelio/doc/modelio_gltf_embedded_buffer.md). No external files or network addresses are opened. The conversion budget includes JSON without the URI, decoded bytes and the temporary GLB together. The same scene and rig constraints then apply.

[Русский](STYX_TERMINAL_PREVIEW_MOTION_GLB.ru.md)

```as3
var port:* = StyxTerminal;
var clip:* = port.previewMotionGLB(bitmap, payload, 0);
```

Use flashvm.StyxTerminal in the paired IDE root with FVM_BUILD_MODELIO=ON. Supply a live owner-local BitmapData, standard Base64 of a complete trusted GLB 2.0 in payload and an integer zero-based index. [previewModelGLB](STYX_TERMINAL_PREVIEW_MODEL_GLB.md) describes the caller restrictions. The method is synchronous with no file reads or mesh changes. See [ModelIO](../../common/modelio/doc/modelio_gltf_decode_motion.md) for admission limits.

The first three numbers in the array give clip, joint and key counts. Name and parent index pairs follow in palette order. Each frame has a timestamp in seconds from animation time zero and seven numbers per joint, local XYZ followed by quaternion XYZW. For LINEAR-only clips the array ends here. If any channel uses STEP or CUBICSPLINE, append one extra integer per joint in palette order. Bit 0 holds translation and bit 1 holds rotation until the next exact key. These bits apply between all samples. Both paths use the union of channel times including zero. Unsupported data, a bad index or decoder budget refusal returns zero. VM resource limits may interrupt the call. The [viewer](../../ide/tutorials/viewer-motion.md) requires matching case-sensitive names, parents, joint order, axes and scale.

Bits 2 and 3 select cubic translation and rotation. A path cannot be both cubic and STEP. With any cubic path, the masks are followed by 15 numbers for every key and joint in pose order. Each group contains the raw quaternion length, incoming XYZ and XYZW, then outgoing XYZ and XYZW per second. The [viewer](../../ide/as3/RigSpline3D.as3) scales translation derivatives by mesh radius. The [decoder](../../common/modelio/doc/modelio_gltf_decode_motion.md) returns slopes on the merged clock. Try the second orca clip.

[IDE](../../ide/tests/check_viewer_motion.py) `--glb --sample red-fox --format glb --next-glb`
