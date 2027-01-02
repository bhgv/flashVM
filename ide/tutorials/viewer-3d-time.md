# RigMesh3D.selectTime

[Русский](viewer-3d-time.ru.md) · [Key selection](viewer-3d-rig.md) · [3D viewer](viewer-3d.md)

![An elbow advances through a half-way rotation between times 0 and 4](images/viewer-3d-time.svg)

A mesh can have only a few authored keys and still move smoothly between them. The viewer blends each bone's local translation linearly and its rotation along the shortest arc of unit quaternions. The bone hierarchy and inverse bind transformations then rebuild the weighted skin.

## Try it in the viewer

Open `models/woman/woman.smd` in **Files → 3D viewer**. Hold **Ctrl+Shift** and turn the wheel one notch forward. The status shows `t=0.25/8`. Continue until time 1 and compare it with a single Shift+wheel step starting at zero. Turn backwards to restore the pose. At either end, fine steps clamp to the clip interval. Ordinary Shift+wheel still selects the next or previous authored key.

## API

```as3
selectTime(time:Number):Boolean
```

Include [RigMesh3D](../as3/RigMesh3D.as3) and [RigPose3D](../as3/RigPose3D.as3) in the AS3 viewer project. Use a successfully parsed rig. Call from the display owner; the synchronous calculation does not open files or start a timer.

| Member | Contract |
|---|---|
| time | Finite SMD time in the inclusive interval 0 to duration. Fractional times and unequally spaced keys are allowed. |
| duration | Read-only by convention, final authored time. Zero for a one-pose rig. |
| frameIndex | Index of the key at or immediately before time. |
| frameTime | Requested time, including fractional values. |

Success returns true, clears manual rotations and replaces the skinned points and joint arrays. An exact key produces the original sample. Invalid time, including NaN and infinity, or an unloaded rig returns false without changing the pose.

```as3
import desktop.RigMesh3D;
var rig:* = new RigMesh3D();
if (rig.parse(sourceText) && rig.selectTime(0.5)) {
    trace(rig.frameTime);
    trace(rig.posedJoints.length);
}
```

For example, the authors can place the keys at times 0 and 4. At time 2 each translation is halfway between key values. If an elbow rotates from 0 to 90 degrees, the interpolated rotation is 45 degrees. Interpolation also crosses the ±180-degree seam along the short arc. The [test](../tests/rig3d/DesktopView.as3) checks this with rotations +170 and −170 degrees and verifies constant bone length. The [gesture test](../../flashVM/tests/avm2_viewer_rig.cpp) checks the intermediate visible skin in both engines.

## Sparse keys
The complete reference at time 0 is followed by local updates. Here ID 1 (the elbow) changes, while ID 0 retains its last translation and rotation; time 3 explicitly holds the time 2 pose. Include this skeleton in a model containing the matching nodes and triangles.

```text
skeleton
time 0
0 0 0 0 0 0 0
1 1 0 0 0 0 0
time 2
1 1 0 0 0 0 1.57079632679
time 3
end
```

The parser expands sparse keys before normalizing the mesh. Translations are copied per key so the normalization cannot accidentally apply repeatedly to inherited coordinates. Rotations are shared read-only internally. The bundled woman.smd uses this representation. No playback rate is encoded by SMD itself. Separate animation files and automatic playback are future work.
