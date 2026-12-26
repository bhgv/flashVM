# AS3 tutorial: live GraphicsPath editing

[Русский](README.ru.md) · [Source](GraphicsPathObjectTutorial.as) · [Class reference](../../../doc/AVM2_SWF10_GRAPHICS_PATH_OBJECT.md)

From the repository root, after preparing the player-images build and the pinned ASC compiler as described in the [SWF10 geometry tutorial](../swf10_geometry/README.md):

```sh
cmake --build build-r04 --target flashvm_tests_avm2_timeline
python3 flashVM/tests/fixtures/avm2/swf10/run_asc_trace.py --ruffle ruffle-asc --runner build-r04/flashvm_tests_avm2_timeline flashVM/examples/actionscript/swf10_graphics_path_object/GraphicsPathObjectTutorial.as
```

1. Construct an empty path and start its command list with a move and a line.
2. Construct a second object from the existing vectors and append two lines. Both objects retain the same vector identities.
3. Draw the completed triangle through Graphics.drawPath with its winding and test two points.

Expected trace:

```text
commands 4 true
hit true false
```

| API | Purpose |
|---|---|
| [GraphicsPath, moveTo, lineTo](../../../doc/AVM2_SWF10_GRAPHICS_PATH_OBJECT.md) | Create and edit the live path. |
| [Graphics.drawPath](../../../doc/AVM2_GRAPHICS_DRAWPATH.md) | Draw the current vector contents. |
| [Graphics.beginFill, endFill](../../../doc/FVM_GRAPHICS_CLIP_DRAW_PATH.md) | Select current style and publish the retained path. |
| [DisplayObject.hitTestPoint](../../../doc/AVM2_DISPLAYOBJECT_SPATIAL_HIT.md) | Query retained shape coverage. |
| [fvm_graphics_path_vector_append](../../../doc/FVM_GRAPHICS_PATH_VECTOR_APPEND.md) | Shared native append under interpreter and JIT. |

The example does not need drawGraphicsData or GPU support.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_graphics_path_vector_append` | function | [include/flashvm/graphics_path.h:70](../../../include/flashvm/graphics_path.h#L70) |
<!-- source-links:end -->
