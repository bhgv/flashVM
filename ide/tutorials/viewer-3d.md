# 3D workshop. Inspect models and pose the skeleton

[CAD flange](../as3/models/README.md) is a 2418-triangle OBJ generated from exact BRep.

**0.3120 · glTF.** Open [manta-ray-rigged.gltf](../as3/models/README.md) from the shared dialog. The camera starts and resets at 48° for a broad, shallow skeleton. Other models retain 14°. Only bind pivots enter the calculation so a pose change cannot alter the reset angle.

**0.3117 · Changing a model.** The IDE runs a synchronous full System.gc() before fetching a chosen file. After a successful VFS transfer of a supported model it stops playback, drops the old source, clip, bones and native geometry and collects again before parsing. A malformed replacement can therefore leave an empty viewport. Use Open again. Motion keeps the rig and validates the new clip before switching. The viewer collects temporary data after the callback returns and releases the active model on close. A full pass can pause the UI. It reclaims unreachable VM values, with no promise that the process will return memory to the OS immediately.

**0.3032 · AS3 viewer.** Start `./8.sh` and open a model. With a hardware EGL ES3 context the window can request **GPU direct**. `--renderer gles3-software` also allows a diagnostic driver (**GLES3 SW direct**). Use `--renderer cpu` to compare. On exit, `FlashVM direct model hardware=1 frames=N` counts frames actually presented using hardware. A zero hardware flag denotes software. The ordinary mesh counters still include thumbnails.

**0.3025 · IDE camera.** The desktop processes every pointer delta, wheel step and pose change in order. It draws the accumulated pose once per turn. Direction changes at a zoom limit apply within the burst. A new joint pick uses its updated projection. Standalone SWF playback still draws immediately.

Run the [paired test](../tests/check_as3_file_dialog.py) with `--camera-burst` and the usual `--player`, `--movie`, `--font` and `--disvm` paths using its SDL test wrapper. It checks zoom to the lower limit, reversal and rotation to an almost edge-on view. The PLY quad fixture needed five draws instead of 23 on CPU and software GLES3, including three before motion. Counts depend on input grouping and do not measure device FPS.

[Colored PLY models in the IDE](../tutorials/viewer-3d-ply.md)

[Checking the IDE 3D driver](../../flashVM/doc/STYX_RPC_PLAYER.md#mesh-renderer). Run `./8.sh --list-renderers` to identify the driver. Use `./8.sh --renderer auto` for GLES and CPU counters on exit.

[GLB in the IDE with StyxTerminal.previewGLB](../../flashVM/doc/STYX_TERMINAL_PREVIEW_GLB.md). The installer builds `models/planet/planet.glb`. Add `--glb` to the paired test for a ModelIO-enabled player.

[Русский](viewer-3d.ru.md) · [Course](flash-3d-start.md) · [Projection API](flash-3d-api-camera.md)

In the AS3 desktop choose **Files → 3D viewer** and press **Open…**. The [shared file dialog](../as3/FILE_DIALOG.md) shows GLB, OBJ, PLY, STL and SMD files. For example, enter `/models/**/*.obj` and press Enter. Click a row, check the full path and press **Open**. Cancel or a failed VFS read keeps the current model.

![Viewer controls and skeleton joint handles, schematic](images/viewer-3d.svg)

## 1. Open a separate model

The original source models are in `ide/as3/models/` in a checkout, and `models/` in an installed AS3 desktop. They are separate, ordinary model files, never embedded in the IDE SWF. Choose `boat.obj` (97 vertices, 149 triangles) or `beacon.obj` (164 vertices, 290 triangles). Their material library is `palette.mtl`; the viewer currently recognizes its named palette, not arbitrary external textures. The separately built standalone diagnostic movie still contains its two demo meshes for offline regression.

Open [brilliant.stl](../as3/models/brilliant/brilliant.stl), a faceted gemstone with 158 triangles. Switch on Wireframe to see the rings of facets and their diagonals. When exporting from CAD, choose one solid in text STL. The [ASCII STL reader](viewer-3d-stl.md) and ModelIO both accept large meshes. Binary STL requires ModelIO.

### Make your own OBJ

Save the following as `notch.obj` and open it. The upper edge has an inward corner. Wireframe shows three triangles, all clear of the notch.

```text
v 0 0 0
v 2 0 0
v 2 2 0
v 1 1 0
v 0 2 0
vn 0 0 1
usemtl gold
f 1//1 2//1 3//1 4//1 5//1
```

The `v` records give positions and `vn` gives a normal. Each pair `i//1` selects position i and the first normal. [Mesh3D.parse](../as3/Mesh3D.as3) also accepts `v`, `v/vt` and `v/vt/vn` face entries. Negative indices count back from the end of the respective stream already read, starting at −1. Texture and normal indices are checked. The viewer computes flat lighting from the faces. Textures are not drawn yet.

The [triangulator](../as3/Polygon3D.as3) supports simple planar faces with at least three distinct positions, including concave faces. Avoid self-intersections, degeneracy and nearly coincident points. Absolute coordinate values must not exceed 1,000,000.

## 2. Move the camera

Drag with the left mouse button in the free viewport to orbit. Roll the wheel to zoom, or use −/+; drag with the middle button to pan. Reset restores the default view. Wireframe switches between coloured triangles and edges. The clip prevents geometry from spilling into the toolbar.

## 3. Pose the figure

Open `woman.smd`, an original stylized adult female character in Valve SMD version 1 (reference pose, 17 bones, 497 triangles). With Skeleton enabled, drag a gold joint endpoint to pull the hand or foot toward the pointer at its original view depth. The elbow or knee bends automatically and the limb lengths stay fixed. Other joints aim their parent bone at the target. Dragging elsewhere rotates the view. Reset pose restores the initial reference pose independently of the camera.

Two-link inverse kinematics (IK) clamps the target to reachable distance. SMD hand and foot joint names must begin with hand_ or foot_. Anatomical angle limits, collision and pose export are not implemented yet. The sample uses one full-weight bone per vertex; the SMD reader also accepts up to four explicit influences. Hold Shift and turn the wheel over the figure. Nine poses show the arm waving. [Selecting a frame](viewer-3d-rig.md) clears manual changes. General glTF/STEP import is still pending in this viewer.


For fractional time steps use [Ctrl+Shift+wheel](viewer-3d-time.md).

## 4. Runtime graphics

Open a model and read the status line. For solid faces and wireframe the viewer uploads the model once with [BitmapData.setModel3D](../../flashVM/doc/AVM2_BITMAPDATA_SET_MODEL_3D.md), then calls [BitmapData.drawModelWire3D](../../flashVM/doc/AVM2_BITMAPDATA_DRAW_MODEL_WIRE_3D.md) for edges or [BitmapData.drawModel3D](../../flashVM/doc/AVM2_BITMAPDATA_DRAW_MODEL_3D.md) with a five-number camera. GLES retains geometry and a private D24 framebuffer; changing the pose uploads new geometry. The next redraw uses the [player’s renderer policy](../../flashVM/doc/STAGE3D_RUNTIME_RENDERERS.md).

The label reports the last completed pass. **CPU D24** means software faces, **CPU lines** means software edges via [BitmapData.drawModelWire3D](../../flashVM/doc/AVM2_BITMAPDATA_DRAW_MODEL_WIRE_3D.md), **GLES3 SW** means a software GLES driver and **GPU GLES3** means hardware acceleration. **Graphics** is the fallback. The accelerated wireframe draws all edges with a single indexed GL_LINES call, without depth testing. The skeleton stays above the model.
