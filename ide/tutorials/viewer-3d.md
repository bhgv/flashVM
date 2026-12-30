# 3D workshop. Inspect models and pose the skeleton

[Русский](viewer-3d.ru.md) · [Course](flash-3d-start.md) · [Projection API](flash-3d-api-camera.md)

In the AS3 desktop choose **Files → 3D viewer**, not Help. Press **Open…** inside the viewer. The directory dialog reads the actual DisVM VFS. Navigate with Parent, Workspace, Previous and Next, select a filename and press Open. You can also enter its absolute VFS path; a directory path ends in a slash. An invalid or oversized file leaves the previous model available.

![Viewer controls and skeleton joint handles, schematic](images/viewer-3d.svg)

## 1. Open a separate model

The original source models are in `ide/as3/models/` in a checkout, and `models/` in an installed AS3 desktop. They are separate, ordinary model files, never embedded in the IDE SWF. Choose `boat.obj` (97 vertices, 149 triangles) or `beacon.obj` (164 vertices, 290 triangles). Their material library is `palette.mtl`; the viewer currently recognizes its named palette, not arbitrary external textures. The separately built standalone diagnostic movie still contains its two demo meshes for offline regression.

## 2. Move the camera

Drag with the left mouse button in the free viewport to orbit. Roll the wheel to zoom, or use −/+; drag with the middle button to pan. Reset restores the default view. Wireframe switches between coloured triangles and edges. The clip prevents geometry from spilling into the toolbar.

## 3. Pose the figure

Open `woman.smd`, an original stylized adult female character in Valve SMD version 1 (reference pose, 17 bones, 497 triangles). With Skeleton enabled, drag a gold joint endpoint to pull the hand or foot toward the pointer at its original view depth. The elbow or knee bends automatically and the limb lengths stay fixed. Other joints aim their parent bone at the target. Dragging elsewhere rotates the view. Reset pose restores the initial reference pose independently of the camera.

Two-link inverse kinematics (IK) clamps the target to reachable distance. SMD hand and foot joint names must begin with hand_ or foot_. Anatomical angle limits, collision and pose export are not implemented yet. The sample uses one full-weight bone per vertex; the SMD reader also accepts up to four explicit influences. The viewer accepts a single zero-rest-rotation SMD reference pose and one-token bone names. Animation tracks, arbitrary bind rotations, textures, general glTF/GLB/STEP and high-resolution meshes are not imported by this SWF viewer yet.

## 4. Runtime graphics

The viewer draws projected triangles through SWF 9 Graphics on the CPU. The SWF 13 Stage3D runtime has its own EGL/GLES hardware-or-CPU selection, described in [runtime renderer selection](../../flashVM/doc/STAGE3D_RUNTIME_RENDERERS.md). The optional GPU and model-loading APIs are independent of this file dialog.
