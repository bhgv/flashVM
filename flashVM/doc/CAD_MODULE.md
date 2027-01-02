# Exact CAD native module

[Flange model and generator](../../ide/as3/models/README.md) use the public C ABI to model and export OBJ.

[Русский](CAD_MODULE.ru.md) · [Building the kernel](../../external/occt/README.md) · [Stateful C ABI](NATIVE_MODULE_STACK.md)

The optional module keeps exact OCCT BRep shapes in native state and exposes operations through the same rooted, Lua-like local stack ABI as other modules. The VM owns only counted string identifiers and generated OBJ text, not native pointers. The mesh layer is display/export only; edits operate on exact geometry. Smooth normals are stored in OBJ, but the simple AS3 OBJ viewer currently validates their indices and uses flat triangle lighting, not interpolated normals. No GPU or system CAD installation is required. STEPcode remains independent.

A trusted host loads the absolute module path and creates the CAD object. Each open owns up to 128 shapes; release unused handles with CAD.drop/CAD.clear. Owner detachment or module close releases them all; ordinary VM GC cannot infer whether a native shape is still wanted from a plain string. Identifiers are session-scoped, not authorization tokens or permanent topology names. Numeric input parameters are finite and bounded to ±1e6. At most 512 input points, 50,000 unique topological subshapes per accepted result, 300,000 mesh vertices, 200,000 triangles, 16 MiB OBJ text. These are admission/output limits, not a hard OCCT heap or CPU quota: the kernel may allocate before checking the result. Calls are synchronous. Remote DisVM transport, multi-face support, guide-as-boundary width variation for curved/composite rails, material/texture export, STEP-to-BRep conversion, parametric history, stable topology naming and IDE CAD editing tools are not implemented.

## Using the module

The host creates and publishes the CAD object before starting the script. In a C host:

```c
FVM_NativeModule *module = 0;
FVM_Object *cad = 0;
FVM_Result status = fvm_native_module_open(context, absolute_path, 0, &module);
if (status == FVM_OK) {
    status = fvm_native_module_object(module, &cad);
}
if (status == FVM_OK) {
    status = fvm_native_extension_publish(context, "CAD", 3, cad);
}
```

In AS3, import the common namespace and obtain the CAD object:

```actionscript
import flashvm.Extensions;
var CAD:Object = Extensions.CAD;
var box:String = CAD.box(10, 10, 10);
var rounded:String = CAD.fillet(box, 0.5);
```

In AS1/AS2 use `Extensions.CAD.box(...)`; the host may also publish the CAD
object itself with [`fvm_set_global`](../include/flashvm/value.h#L129), not each method. In C use
`fvm_object_call(context, cad, "box", ...)`. Each new [`fvm_native_module_open`](../include/flashvm/native_module.h#L136)
creates an independent shape table even within one [FVM_Context](../src/core/runtime.hpp#L382). A handle from
one open cannot be used in the other. The old global `cadBox`, `cadFillet`
and similar names have been replaced by short object member names; the loader
does not install them as globals.

Call `CAD.drop(handle)` or `CAD.clear()` to retire shapes in the session.
At shutdown the host revokes callbacks and releases state with
`fvm_native_module_close(module)`, then removes the published name using
`fvm_native_extension_unpublish(context, "CAD", 3, cad)` (if published).
If close fails, retain the handle and retry after active calls have ended.
Saved method references cannot enter the library after successful close.
Close any successfully opened handle even when object assembly/publication
fails. See [the general mechanism](NATIVE_EXTENSION_OBJECTS.md).

Exact profiles can contain circular arcs, ellipses and polynomial Bezier
curves; `CAD.join` connects edges/wires without approximation.
`CAD.face(outer,hole1,...)` builds a plane with holes. Translation, rotation
and uniform scale return new figures without retiring the source handles.

## Exports

| Function | Operation |
| --- | --- |
| [CAD.box](CAD_CADBOX.md) | Create a solid box from the origin. |
| [CAD.wire](CAD_CADWIRE.md) | Construct a polygonal wire. |
| [CAD.curve](CAD_CADCURVE.md) | Interpolate a smooth B-spline wire. |
| [CAD.face](CAD_CADFACE.md) | Construct a planar face with optional holes. |
| [CAD.surface](CAD_CADSURFACE.md) | Fit a C2 B-spline surface. |
| [CAD.extrude](CAD_CADEXTRUDE.md) | Extrude an exact profile linearly. |
| [CAD.revolve](CAD_CADREVOLVE.md) | Revolve a profile around an axis. |
| [CAD.sweep](CAD_CADSWEEP.md) | Sweep a profile along a curved path. |
| [CAD.sweepSections](CAD_CADSWEEPSECTIONS.md) | Sweep up to 16 different sections along a spine with explicit frame. |
| [CAD.loft](CAD_CADLOFT.md) | Build a section-to-section loft. |
| [CAD.offset](CAD_CADOFFSET.md) | Offset a face/shell along its normal. |
| [CAD.thicken](CAD_CADTHICKEN.md) | Create a solid from a surface with normal thickness. |
| [CAD.fuse](CAD_CADFUSE.md) | Find the Boolean union. |
| [CAD.cut](CAD_CADCUT.md) | Subtract the second shape from the first. |
| [CAD.common](CAD_CADCOMMON.md) | Find the Boolean intersection. |
| [CAD.fillet](CAD_CADFILLET.md) | Round exact edges with a constant radius. |
| [CAD.chamfer](CAD_CADCHAMFER.md) | Bevel exact edges. |
| [CAD.volume](CAD_CADVOLUME.md) | Measure exact closed-solid volume. |
| [CAD.mesh](CAD_CADMESH.md) | Produce an OBJ display mesh with smooth normals within each face. |
| [CAD.drop](CAD_CADDROP.md) | Release one shape. |
| [CAD.clear](CAD_CADCLEAR.md) | Release all shapes of the current open. |
| [CAD.faceAt](CAD_CADFACEAT.md) | Select an exact face from topology. |
| [CAD.prismLimit](CAD_CADPRISMLIMIT.md) | Build an additive or subtractive prism feature to a limiting face. |
| [CAD.edgePath](CAD_CADEDGEPATH.md) | Select an exact edge as a wire, preserving its surface representation. |
| [CAD.circle](CAD_CADCIRCLE.md) | Construct an exact full circle as a closed wire. |
| [CAD.ellipse](CAD_CADELLIPSE.md) | Construct an exact elliptic wire. |
| [CAD.arc](CAD_CADARC.md) | Construct an exact circular arc. |
| [CAD.bezier](CAD_CADBEZIER.md) | Construct an exact polynomial Bezier wire. |
| [CAD.join](CAD_CADJOIN.md) | Join connected exact wires or edges. |
| [CAD.translate](CAD_CADTRANSLATE.md) | Translate an independent exact copy. |
| [CAD.rotate](CAD_CADROTATE.md) | Rotate an independent exact copy. |
| [CAD.scale](CAD_CADSCALE.md) | Uniformly scale an independent exact copy. |

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_Context` | struct | [src/core/runtime.hpp:382](../src/core/runtime.hpp#L382) |
| `fvm_native_extension_publish` | function | [include/flashvm/native_module.h:221](../include/flashvm/native_module.h#L221) |
| `fvm_native_extension_unpublish` | function | [include/flashvm/native_module.h:231](../include/flashvm/native_module.h#L231) |
| `fvm_native_module_close` | function | [include/flashvm/native_module.h:252](../include/flashvm/native_module.h#L252) |
| `fvm_native_module_object` | function | [include/flashvm/native_module.h:196](../include/flashvm/native_module.h#L196) |
| `fvm_native_module_open` | function | [include/flashvm/native_module.h:136](../include/flashvm/native_module.h#L136) |
| `FVM_NativeModule` | struct | [src/capi/native_module.cpp:26](../src/capi/native_module.cpp#L26) |
| `FVM_Object` | struct | [src/core/runtime.hpp:235](../src/core/runtime.hpp#L235) |
| `fvm_object_call` | function | [include/flashvm/value.h:184](../include/flashvm/value.h#L184) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `fvm_set_global` | function | [include/flashvm/value.h:129](../include/flashvm/value.h#L129) |
<!-- source-links:end -->
