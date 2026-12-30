# 3D workshop. Turn the sailboat and edit its mesh

[Русский](viewer-3d.ru.md) · [Course](flash-3d-start.md) · [Projection API](flash-3d-api-camera.md)

In the AS3 desktop, choose **Help → 3D viewer** on the right shelf. Leave this reader open alongside it. If both interfaces are installed, select AS3 using the [launch instructions](../as3/README.md). A sailboat should appear immediately. Both samples travel inside the SWF.

![Both samples in the same viewport with vertex and face counts](images/viewer-3d.svg)

## 1. Check the geometry

Select [Sailboat](../as3/models/boat.obj.txt). Look for 40 vertices and 53 triangles in the status line. Press **Right** twice. The azimuth changes from −28° to 2°. Switch on **Wireframe**. The internal edges reveal a point on each sail that lies outside the plane of its three corners.

Select [Beacon](../as3/models/beacon.obj.txt). Expect 73 vertices and 142 triangles. Press **Up** until the pitch reaches 90°. Look at the rings forming the tower and lantern. **−** and **+** change the scale. **Reset** restores solid faces, the original angles and 100% scale. Changing models also resets the camera.

## 2. Load a variation

With the viewer in front, **Ctrl+C** copies the entire displayed OBJ through the IDE clipboard. Create an empty source tab, paste the text and change `usemtl gold` to `usemtl coral`. For a first experiment you can also paste just these five lines.

```obj
v -1 -1 0
v 1 -1 0
v 0 1 0
usemtl gold
f 1 2 3
```

The first line places the lower left corner at coordinates X, Y, Z. The second places the lower right corner. The third places the tip above them. The fourth sets the colour for the next face. The fifth connects the vertices by one-based index. Change the third coordinate of the tip from 0 to 1. Turn the model sideways to see the tilt.

Keep the tab active, choose **Help → 3D viewer** again and click **OBJ from editor**. Each menu invocation takes a fresh snapshot. The tab can remain unsaved and uncompiled. Repeat both actions after every edit. Closing the window releases the copy and leaves the draft intact.

## 3. Diagnose a bad face

Change the last line to `f 1 2 4`. The viewer points to line 5 and keeps the previous model. Restore 3 or try `f -3 -2 -1`. Negative indices count back from the most recent vertex. Zero is invalid.

The [reader](../as3/Mesh3D.as3) accepts triangular faces with position indices, # comments and the palette ink, ocean, coral, gold, sand, ivory. Unrecognised materials appear turquoise. No external MTL is read. Convert faces with UVs, normals or four corners to position triples first. One snapshot allows 32,768 AS3 string length units, 256 vertices and 384 faces. Each coordinate has a maximum absolute value of 1,000,000 inclusive.

## 4. Compare the output paths

The [IDE window](../as3/Viewer3D.as3) runs in SWF 9. The [projection code](../as3/MeshProjection.as3) fits the normalised mesh to the view, computes lighting and draws with Graphics from far to near. Sorting by average depth can misorder intersecting triangles. For per-pixel visibility, see the [depth buffer lesson](flash-3d-depth.md).

The separate [SWF 13 check](flash-3d-api-host.md) feeds these same models to Stage3D with AGAL and verifies colour and depth. In this test AUTO tries hardware GLES 3, while SOFTWARE forces CPU rendering. Use the [driver probe](../../flashVM/doc/STAGE3D_GLES.md) and check the test counters.

To build a [standalone SWF](../as3/viewer/DesktopView.as3), build DisVM with the compiler service. From the repository root substitute your path to disvm with desktop-as3-build.dis alongside it.

```sh
python3 ide/build_as3_view.py viewer.swf --viewer --disvm /path/to/disvm
```

The FlashVM host needs graphics, fonts and a registered face for TextField. In the standalone SWF the **Triangle** button shows the control triangle. Clipboard integration is available in the IDE.

[Parser check](../tests/check_viewer3d.py) · [Project by hand](flash-3d-project.md) · [ModelIO](../../common/modelio/README.md)
