# Colored PLY models in the IDE

[Русский](viewer-3d-ply.ru.md) · [3D viewer](viewer-3d.md) · [Shared file dialog](../as3/FILE_DIALOG.md)

Run `./8.sh` and choose **Files → 3D viewer → Open**. In the installed models folder, enter `*.ply`, switch to **Icons** and open **balloon.ply**. Look for stripes, suspension ropes and a basket in the icon and the viewer. Drag with the left button to orbit and use the wheel to zoom. To build the sample from a checkout run `python3 ide/build_ply_example.py balloon.ply`.

## What loads

In the paired ModelIO desktop the worker requests a DisVM snapshot through source operation B. The local root movie calls `StyxTerminal.previewPLY(bitmap, base64)` under the same rules as [previewGLB](../../flashVM/doc/STYX_TERMINAL_PREVIEW_GLB.md). It returns the triangle count or 0. Failure preserves the previous geometry and pixels.

The decoder accepts PLY 1.0 ASCII, binary LE and BE. Simple planar polygons, including concave faces, are triangulated in source winding. Only referenced positions affect framing. Face RGB takes precedence over vertex RGB and the default teal tint. Selected colors must be opaque. Face normals override vertex normals. Missing or zero normals use the triangle normal. Since 0.3022 CPU and GLES interpolate lit vertex colors with perspective correction. Orbit the balloon to see smooth shading across the envelope and flat faces on the basket. UVs and explicit edges are ignored. Points or edges alone cannot be opened.

## Limits and checks

The 88 × 48 icon uses files up to 32 KiB. Opening accepts up to 768 KiB before Base64, 12,288 input vertices and 4096 output triangles. The decoded snapshot and working arrays share 8 MiB or the smaller runtime cap. Triangulation has 4,194,304 work units. Invalid indices, degenerate and self-intersecting polygons fail.

The [native test](../../flashVM/tests/model_preview_ply.inc) checks a notch and malformed inputs. Use `--ply` in the [paired test](../tests/check_as3_file_dialog.py) to check icon and viewer pixels, or `--launcher` to check draw counters in both modes. See [player diagnostics](../../flashVM/doc/STYX_RPC_PLAYER.md#mesh-renderer) for the video driver.
