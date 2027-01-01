# Apply a separate BVH motion to the 3D viewer

[Русский](viewer-motion.ru.md) · [3D viewer](viewer-3d.md) · [Time interpolation](viewer-3d-time.md)

Open an SMD model containing a weighted mesh and a reference pose. Select **Motion…** in the very same VFS file dialog, then select a Biovision Hierarchy motion (`.bvh`, or `.bhv` if its contents really are BVH). Compatible motions replace only the sampled poses: geometry, weight assignments, inverse bind matrices and camera stay in memory. An invalid motion leaves the previous geometry and clip available.

Press **Play** to loop, **Pause** to stop on the current pose, or use Shift+wheel for authored keys and Ctrl+Shift+wheel for fractional time. Reset pose seeks to the first key of the active clip. Moving a bone manually pauses playback. A new model clears the independent clip. Playback uses elapsed milliseconds and skips late frames rather than slowing down the motion. The displayed fps is the measured rate of pose update requests, not a GPU fence measurement. Embedded SMD samples use a nominal 30 samples/s because SMD contains no rate metadata. BVH uses its declared Frame Time in seconds.

## Compatibility

The reader expects a rooted hierarchy, named ROOT/JOINT entries, OFFSET, CHANNELS and optional End Sites, then MOTION, Frames and Frame Time. The channel list determines the order of quaternion composition, including nonstandard Euler orders. It accepts Y-up coordinates and degrees. It matches joint names without regard to case, requires the same parent topology and joint count (in any sibling order), retains the target bind offsets and scales translation channels using the ratio of matched segment lengths. For a one-joint or degenerate skeleton with no nonzero segment pairs, translation scaling is zero. It composes rotations in the target joint's local frame; general retargeting between different bone axes, names or hierarchies is still future work. There is no automatic conversion from a Biped binary .bip: export a compatible BVH clip from the authoring application first.

Current admission: source at most 2,097,152 AS3 string units, 64 joints, 2048 frames and 32,768 joint/pose records per clip; Frame Time 0.0001–10 seconds, input numbers within ±1,000,000 and normalized local translations within radius 100. Duplicate channels/names, malformed hierarchy, trailing samples and mismatched rigs are rejected. The source reader, the binding and native FK/skin pipeline are reused; a clip need not have its own mesh.

[Format background](https://research.cs.wisc.edu/graphics/Courses/cs-838-1999/Jeff/BVH.html) · [Reader](../as3/BvhMotion3D.as3) · [Playback](../as3/ViewerMotion3D.as3) · [Rig checks](../tests/rig3d/DesktopView.as3)
