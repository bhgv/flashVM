# SWF 10 Graphics option classes

[Русский](AVM2_SWF10_GRAPHICS_OPTIONS.ru.md) · [Graphics.drawPath](AVM2_GRAPHICS_DRAWPATH.md) · [Graphics.drawTriangles](AVM2_GRAPHICS_DRAWTRIANGLES.md)

[GraphicsPath object](AVM2_SWF10_GRAPHICS_PATH_OBJECT.md)

Use the three class tokens from flash.display. Numeric selectors are shared with the C path API; no duplicate command decoder.

[flash.text.engine](AVM2_SWF10_TEXT_OPTIONS.md)

| Class | Static constants | Native values |
|---|---|---|
| GraphicsPathCommand | NO_OP, MOVE_TO, LINE_TO, CURVE_TO, WIDE_MOVE_TO, WIDE_LINE_TO | 0, 1, 2, 3, 4, 5 |
| GraphicsPathWinding | EVEN_ODD, NON_ZERO | evenOdd, nonZero |
| TriangleCulling | NONE, POSITIVE, NEGATIVE | none, positive, negative |

```actionscript
import flash.display.GraphicsPathCommand;
import flash.display.GraphicsPathWinding;
import flash.display.TriangleCulling;
```

[Class names](../src/avm2/display_options.cpp#L290) · [Qualified names](../src/avm2/display_options.cpp#L338) · [Constant table](../src/avm2/display_options.cpp#L94) · [Constant read](../src/avm2/display_options.cpp#L421) · [C selectors](../include/flashvm/graphics_path.h#L14).

A constant is a fixed, own, non-enumerable member; assigning it raises ReferenceError #1074. The tokens use the existing native option class mechanism. Explicit instance typing and complete historical class constructor reflection are not claimed. CUBIC_CURVE_TO is deferred until the SWF 13 profile; numerical C cubic support already exists.

The [shared version check](../src/avm2/builtin_version.hpp#L27) governs [ABC admission](../src/avm2/prepare.cpp#L185) and [reflective definition lookup](../src/avm2/reflection_definitions.inc#L83). SWF 9 does not admit direct new class references; reflective hasDefinition returns false for these native names and getDefinitionByName raises ReferenceError #1065. Existing SWF 10 geometry/vector names use the same check. User-authored visible domain definitions are looked up first; mixed Loader version semantics still need independent testing.

[Tutorial](../examples/actionscript/swf10_graphics_options/README.md) · [Real SWF 10 fixture](../tests/fixtures/avm2/graphics_options/GraphicsOptionsMovie.as) · [SWF 9 reflective fixture](../tests/fixtures/avm2/graphics_options_gate/GraphicsOptionsGateMovie.as) · [SWF 9 static fixture](../tests/fixtures/avm2/graphics_options_static_gate/GraphicsOptionsStaticGateMovie.as) · [Admission runner](../tests/avm2_graphics_options_admission.cpp)
