# BitmapData.setModel3D

[BitmapData.drawModelWire3D](AVM2_BITMAPDATA_DRAW_MODEL_WIRE_3D.md)

Trusted host GLB data can instead populate the same model through [fvm_bitmap_set_model_glb](FVM_BITMAP_SET_MODEL_GLB.md).

[Русский](AVM2_BITMAPDATA_SET_MODEL_3D.ru.md) · [API](API_INDEX.md) · [drawModel3D](AVM2_BITMAPDATA_DRAW_MODEL_3D.md)

`setModel3D(points:Array, faces:Array):Boolean` is a FlashVM extension for a live BitmapData in SWF 9 and later. It copies plain, dense arrays on the display owner, without keeping any script object or requiring an external model library.

- `points`: one or more rows of exactly three finite Numbers, XYZ in normalized model units within a sphere of radius 3 centred at the origin.
- `faces`: one or more rows of exactly four Numbers: three integer zero-based point indices and an opaque integer RGB24 (0–16777215). The input order is preserved for equal depths.
- Two empty arrays release the native model; the bitmap pixels are unchanged.

The method calculates one two-sided face normal per triangle, expands the corners into a native immutable copy and returns true. Invalid data (including holes, wrong dimensions, out-of-range values) returns false and retains the previous model. Wrong argument types and disposed bitmaps use ordinary AVM2 errors. Allocation and execution-budget errors propagate. Keep the original arrays if you need to edit them; changes do not affect the native model until upload. Each nonempty successful upload receives a new owner-local 64-bit revision. Cloning the bitmap copies its native model independently with the same revision until either bitmap uploads a replacement; invalid input does not advance it. Since v0.2977 a clone of a locked bitmap copies the current writable pixels and starts unlocked, with no shared frozen paint-picture pointer; disposal or unlock of either instance cannot release the other’s picture. The counter never wraps: after 2^64−1 revisions, zero selects the exact-byte cache. The revision is private and not serialized; bitmap snapshot transport contains pixels only. Disposing releases the model. A device retains at most one copied GPU geometry until replacement, renderer switch or context teardown.

Use [drawModel3D](AVM2_BITMAPDATA_DRAW_MODEL_3D.md) to change only the camera. The [IDE viewer](../../ide/as3/MeshViewRenderer.as3) uploads again when the points or faces array identity changes, including skinned pose changes.

[Implementation](../src/avm2/bitmap_model.cpp) · [Source-only test](../tests/avm2_model_preview.cpp)

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_bitmap_set_model_glb` | function | [include/flashvm/model_preview.h:36](../include/flashvm/model_preview.h#L36) |
<!-- source-links:end -->
