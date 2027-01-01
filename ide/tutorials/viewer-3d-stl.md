# Mesh3D.parseStl

## Binary STL in the IDE

In the paired AS3 desktop with ModelIO choose Files → 3D viewer → Open. Select an STL from the table or by thumbnail. Thumbnails retain their 32 KiB limit. Orbit the model and switch on wireframe. ASCII models retain source copying.

The [DisVM service](../dis/app/desktop-viewer-files.b) reads one snapshot. An exact match between byte length and facet count identifies binary STL even with a `solid` header. Operation Q returns `k!STL!` and Base64. After removing the prefix the [viewer](../as3/MeshViewRenderer.as3) calls `StyxTerminal.previewSTL(bitmap, payload)` on the trusted root movie. It returns the face count or zero on refusal. Publication is atomic. The viewer accepts 1–4096 triangles without vendor attributes. Normals follow vertex winding. Degenerate faces, infinity and NaN are rejected. The [test](../tests/check_as3_file_dialog.py) with `--stl` builds a temporary file.

## Native text STL loading since 0.3027

The viewer and icons share one [ModelIO importer](../../flashVM/src/capi/model_preview_stl.inc) for both STL encodings. For text the trusted root movie passes a string prefixed with `!ASCII!` to previewSTL. The prefix is added in memory and does not belong in the file. The DisVM exchange is unchanged. Ctrl+C copies the original text.

The 131,072-byte file limit applies before parsing. Text records hit that limit before the shared ceiling of 4096 facets. Geometry stays with the renderer across camera turns. The [paired test](../tests/check_as3_file_dialog.py) with `--ascii-stl` opens a 392-triangle grid through 8.sh. Without ModelIO or when its strict syntax rejects a file, AS3 still supports comments and line diagnostics. The limits below concern this fallback and direct parseStl calls.

## ASCII STL

[Русский](viewer-3d-stl.ru.md) · [3D viewer](viewer-3d.md) · [ASCII STL model](../as3/models/brilliant.stl)

Use this helper to inspect one text STL solid in the AS3 desktop. Supply the entire model as a string already copied from the file service. The helper works in the viewer package in SWF 9. Include [Mesh3D](../as3/Mesh3D.as3), [AsciiStl3D](../as3/AsciiStl3D.as3) and [Polygon3D](../as3/Polygon3D.as3) in the project.

![The 158-facet gemstone and the triangle from the ASCII STL example](images/viewer-3d-stl.svg)

## Syntax

```as3
public function parseStl(text:String):Boolean
```

`text` must contain one `solid` and one closing `endsolid`. Names on those lines are optional labels. Each `facet normal` gives three finite values and contains an `outer loop` with three `vertex` lines. Each vertex supplies XYZ in the model's own units. Close the loop with `endloop` and the facet with `endfacet`. The loader accepts spaces and tabs, blank lines, LF, CRLF or CR line endings, and hash comments. Use lowercase keywords. The viewer derives face lighting from the vertex geometry. It preserves the file axes, centres the bounding box and scales the model to fit a unit sphere.

## Example

```as3
import desktop.Mesh3D;
var source:String = "solid demo\nfacet normal 0 0 1\nouter loop\n" +
    "vertex 0 0 0\nvertex 1 0 0\nvertex 0 1 0\n" +
    "endloop\nendfacet\nendsolid demo\n";
var candidate:* = new Mesh3D();
var triangles:* = null;
var corners:* = null;
if (candidate.parseStl(source)) {
    triangles = candidate.faces;
    corners = candidate.points;
    trace(triangles.length + " " + corners.length);
} else {
    trace("STL error near row " + candidate.line);
}
```

The example prints `1 3`. Each triangle has three independent positions. The fourth entry of each face holds its flat RGB colour. To check a full object, open `models/brilliant.stl` in the installed viewer. It has 158 facets and 474 corners.

## Result, ownership and limits

A successful call returns true and replaces the receiver's arrays. Invalid input returns false. The line number is one-based, or zero when the text exceeds the budget. A truncated file can report the final line. Use a fresh candidate and discard it after failure because it can contain a partially decoded mesh. The desktop retains its last valid model until a replacement succeeds.

The reader accepts 1–384 nondegenerate facets and up to 131,072 AS3 string units. The VFS additionally limits files to 131,072 UTF-8 bytes. Coordinates and normal components must have absolute values at most 1,000,000. Binary STL, several solids in a single file, material maps, vertex welding and topology repair are outside this helper.

Call on the display owner with a copied string. Parsing and fitting are synchronous, without file I/O, callbacks or cancellation. The VM owns the resulting arrays and reclaims them after the last reference is dropped.

[Regression cases](../tests/viewer3d/DesktopView.as3) · [File service](../dis/app/desktop-viewer-files.b)
