# RigMesh3D.selectFrame

[Русский](viewer-3d-rig.ru.md) · [Viewer controls](viewer-3d.md) · [Projection](flash-3d-api-camera.md)

Select one authored pose of a skeletal mesh in the AS3 desktop. This is a helper in the IDE's `desktop` package. Include [RigMesh3D](../as3/RigMesh3D.as3), [RigPose3D](../as3/RigPose3D.as3) and [Mesh3D](../as3/Mesh3D.as3) with the viewer project. The display owner handles the call synchronously. It does not open files, block on a channel or start a timer.

![Left-arm wave at SMD frame indices 0, 1 and 3](images/viewer-3d-rig.svg)

## Try it

In **Files → 3D viewer → Open…** choose [woman.smd](../as3/models/woman/woman.smd). Hold **Shift** and turn the wheel over the model to step through the nine poses. The left arm rises, waves and lowers. With **Skeleton** active, drag the wrist on a raised-arm pose. Selecting another pose clears this edit. **Reset pose** always returns to the original pose at time zero.

## Syntax and result

```as3
import desktop.RigMesh3D;
var mesh:* = new RigMesh3D();
if (mesh.parse(sourceText) && mesh.selectFrame(3)) {
    trace(mesh.frameIndex + " " + mesh.frameTime + " " + mesh.frameCount);
    mesh.resetPose();
}
```

Pass the complete SMD text in `sourceText`. Use a fresh instance for each file and discard it if parsing fails. The sample prints `3 3 9` before returning to the bind pose. To inspect the newly deformed mesh, read `points` and `posedJoints` **after** selection. Each call replaces these arrays. They belong to the same VM and can be released with the mesh.

| Member | Contract |
|---|---|
| `selectFrame(index:Number):Boolean` | Accepts an integer from zero through `frameCount - 1`. Rebuilds the skin and clears manual rotations even when reselecting the same frame. Returns false on an invalid index or an unloaded rig and preserves the current pose. |
| `frameCount:Number` | Number of complete samples including the reference pose. Zero before a successful load. |
| `frameIndex:Number` | Current zero-based ordinal. The caller treats this and the other counters as read-only. |
| `frameTime:Number` | Current time, integer for an authored key or fractional after [selectTime](viewer-3d-time.md). Gaps are allowed. For times 0, 4 and 9, selecting index 1 gives time 4. |

[Intermediate poses with Ctrl+Shift+wheel](viewer-3d-time.md).

## Accepted data

A single SMD version 1 file must contain `nodes`, `skeleton` and `triangles` in order. Use contiguous parent-first IDs, one root and up to 64 joints. Names may contain spaces within double quotes. Provide 1–256 keys starting at time 0 with strictly increasing integers up to 1,000,000. The first key must contain every bone. Bone rows may be in any order, but an ID may appear only once per key. Later keys may contain only changed bones; omitted bones keep the preceding local translation and rotation. An empty later key explicitly holds the previous pose. Each bone row contains local XYZ translation and three Euler angles in radians. All six values must be finite and at most 1,000,000 in absolute value. The viewer composes Z × Y × X rotations and converts file coordinates to X, Z, −Y.

The first sample defines the bind transformation. The viewer applies its inverse before each bone's current world transformation. The mesh remains in the original shape at time zero even when the bind rotations are nonzero. The viewer accepts up to four explicit weights per vertex and assigns any missing weight to the declared parent bone. Separate animation files and automatic playback are outside this profile.

## Measuring motion

The [viewer](../as3/Viewer3D.as3) retains the latest target until presentation or another pick. The [renderer](../as3/MeshViewRenderer.as3) sends rest points, faces and weights through `BitmapData.setSkinnedModel3D`. Subsequent `poseModel3D` calls need only joint transforms. [Native code](../../flashVM/src/avm2/bitmap_skin.inc) computes vertices from rest coordinates and updates normals. The AS3 fallback remains available. The [software rasterizer](../../flashVM/src/capi/graphics_draw.c) recognizes an exact color copy `mov oc,v0.xyzw`. A channel swizzle requires the ordinary shader.

Add `--series` to the command below to compare 15 captures across all three modes. A separate Linux x64 Release CPU measurement included event handling, mesh drawing and stage rendering to memory. On `woman.smd` (17 joints, 497 triangles), each mode and version ran five sets of 24 events per gesture. Register JIT median wrist motion fell from 297.402 to 31.432 ms and wheel rotation from 215.870 to 22.910 ms.

On a separate three-joint, one-triangle model with 240 moves per version and mode, the register JIT median fell from 16.475 to 12.066 ms. Independent medians were 0.018 ms for native mesh update, 1.791 ms for mesh drawing and 7.731 ms for rendering the stage. These measurements exclude window driver and display waits.

## Native poses and GLES3

After `setSkinnedModel3D`, call `bitmap.solveRig3D(joints, frame, goal)` with the [RigMesh3D](../as3/RigMesh3D.as3) and [RigPose3D](../as3/RigPose3D.as3) tables. An empty goal selects forward kinematics. Use `[id, links, x, y, z]` for a one- or two-link target. For interpolation supply two more arguments, the upper sample and a fraction in [0,1]. Joint rows hold name, parent, bind pivot, Z and Y edits, a local override or null and inverse bind rotation. Sample rows hold translation, row-major rotation and an XYZW quaternion for interpolation.

The [native solver](../../flashVM/src/standard/bitmap_rig.hpp) interpolates translation linearly and rotation on the short arc, traverses the hierarchy and solves IK. The [method](../../flashVM/src/avm2/bitmap_rig.inc) returns world pivots followed by up to two pairs of joint ID and local matrix. A rejected pose returns false without replacing the mesh. Initial SMD import, controls and picking remain in AS3. Standalone meshes retain the AS3 path.

For both solid faces and wireframes [GLES3](../../flashVM/src/capi/gles/preview_skin.inc) keeps points and weights in a VBO. Pose changes upload three matrix rows per bone. The vertex shader blends up to five influences. The fragment shader derives face normals. [Group bounds](../../flashVM/src/avm2/bitmap_skin_bounds.inc) cap work without evaluating every posed point. Driver failures or loose bounds use exact CPU deformation. The shared texture route also checks bind inputs across VM owners.

The `--gles` run on Mesa llvmpipe used one geometry upload for 14 palette draws per mode. The [connected grid](../../flashVM/tests/graphics_gles_model_skin.inc) with 12,513 points, 24,576 triangles and 64 joints passed 120 pose changes on one upload. This was software GLES3. Physical GPU performance remains unmeasured.

### v0.3039 · CPU gesture comparison

Five alternating pairs on Linux x64 Release replayed 120 events per gesture, mode and version. Medians include input, mesh and rendering to memory. Other checks ran concurrently. Baseline v0.3031, candidate including the shared presentation changes on v0.3033.

| Gesture on woman.smd | Interpreter, ms | Stack JIT, ms | Register JIT, ms |
|---|---:|---:|---:|
| Wrist drag | 48.324 → 23.402 | 47.274 → 22.590 | 46.435 → 22.892 |
| Intermediate pose | 36.228 → 21.078 | 34.305 → 20.112 | 33.106 → 21.846 |

For wrist input and mesh drawing the register JIT took 10.851 ms versus 34.455. The separate stage median was 11.867 ms. This excludes physical presentation.

## Reproduce the gesture test

From the checkout root, set `DISVM` to a compiler-enabled DisVM with `desktop-as3-build.dis`, `RUNNER` to the [flashvm_tests_avm2_viewer_rig](../../flashVM/tests/avm2_viewer_rig.cpp) executable built with graphics, fonts and JIT, and `FONT` to the path of a monospaced TrueType font.

```sh
python3 ide/tests/check_viewer_rig.py --disvm "$DISVM" --runner "$RUNNER" --font "$FONT"
```

The [test](../tests/check_viewer_rig.py) compiles a temporary SWF containing a private copy of `woman.smd`. Its [entry document](../tests/viewer-rig/DesktopView.as3) opens the IDE viewer and loads this text directly. The host sends keyboard and mouse events, checks wrist and foot movement with the skeleton shown and hidden, and compares 15 viewport captures between the interpreter and native JIT. Look for `PASS SWF9 rig viewer`. The default run requires CPU rendering. Add `--gles` to require GLES 3 draws instead. Software drivers such as llvmpipe qualify for this diagnostic. A missing driver or a fallback to CPU fails that run.

[Regression source](../tests/rig3d/DesktopView.as3) · [Test runner](../tests/check_rig3d.py) · [Model generator](../as3/models/generate.py)
