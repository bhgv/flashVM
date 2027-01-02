# Exact CAD native module

[Flange model and generator](../../ide/as3/models/README.md) use the public C ABI to model and export OBJ.

[Русский](CAD_MODULE.ru.md) · [Building the kernel](../../external/occt/README.md) · [Stateful C ABI](NATIVE_MODULE_STACK.md)

The optional module keeps exact OCCT BRep shapes in native state and exposes operations through the same rooted, Lua-like local stack ABI as other modules. The VM owns only counted string identifiers and generated OBJ text, not native pointers. The mesh layer is display/export only; edits operate on exact geometry. Smooth normals are stored in OBJ, but the simple AS3 OBJ viewer currently validates their indices and uses flat triangle lighting, not interpolated normals. No GPU or system CAD installation is required. STEPcode remains independent.

A trusted host loads the absolute module path and registers the selected exports. Each open owns up to 128 shapes; release unused handles with cadDrop/cadClear. Owner detachment or module close releases them all; ordinary VM GC cannot infer whether a native shape is still wanted from a plain string. Identifiers are session-scoped, not authorization tokens or permanent topology names. Numeric input parameters are finite and bounded to ±1e6. At most 512 input points, 50,000 unique topological subshapes per accepted result, 300,000 mesh vertices, 200,000 triangles, 16 MiB OBJ text. These are admission/output limits, not a hard OCCT heap or CPU quota: the kernel may allocate before checking the result. Calls are synchronous. Remote DisVM transport, arbitrary section orientation control, material/texture export, STEP-to-BRep conversion, parametric history, stable topology naming and IDE CAD editing tools are not implemented.

## Using the module

The host registers exported names before starting the script. In a C host:

```c
FVM_NativeModule *cad = 0;
size_t count = 0, i;
FVM_Result status = fvm_native_module_open(context, absolute_path, 0, &cad);
if (status == FVM_OK) {
    status = fvm_native_module_export_count(cad, &count);
    for (i = 0; status == FVM_OK && i < count; ++i) {
        status = fvm_native_module_register(cad, i, 0);
    }
}
```

On success the script may call registered functions, for example
`cadFillet(cadBox(10,10,10),0.5)`. Release unused shapes with
`cadClear()` or `cadDrop(handle)`. The host calls `fvm_native_module_close(cad)`
after use (also on registration failure if the module was opened).

Exact profiles can contain circular arcs, ellipses and polynomial Bezier
curves; `cadJoin` connects edges/wires without approximation.
`cadFace(outer,hole1,...)` builds a plane with holes. Translation, rotation
and uniform scale return new figures without retiring the source handles.

## Exports

| Function | Operation |
| --- | --- |
| [cadBox](CAD_CADBOX.md) | Create a solid box from the origin. |
| [cadWire](CAD_CADWIRE.md) | Construct a polygonal wire. |
| [cadCurve](CAD_CADCURVE.md) | Interpolate a smooth B-spline wire. |
| [cadFace](CAD_CADFACE.md) | Construct a planar face with optional holes. |
| [cadSurface](CAD_CADSURFACE.md) | Fit a C2 B-spline surface. |
| [cadExtrude](CAD_CADEXTRUDE.md) | Extrude an exact profile linearly. |
| [cadRevolve](CAD_CADREVOLVE.md) | Revolve a profile around an axis. |
| [cadSweep](CAD_CADSWEEP.md) | Sweep a profile along a curved path. |
| [cadLoft](CAD_CADLOFT.md) | Build a section-to-section loft. |
| [cadOffset](CAD_CADOFFSET.md) | Offset a face/shell along its normal. |
| [cadThicken](CAD_CADTHICKEN.md) | Create a solid from a surface with normal thickness. |
| [cadFuse](CAD_CADFUSE.md) | Find the Boolean union. |
| [cadCut](CAD_CADCUT.md) | Subtract the second shape from the first. |
| [cadCommon](CAD_CADCOMMON.md) | Find the Boolean intersection. |
| [cadFillet](CAD_CADFILLET.md) | Round exact edges with a constant radius. |
| [cadChamfer](CAD_CADCHAMFER.md) | Bevel exact edges. |
| [cadVolume](CAD_CADVOLUME.md) | Measure exact closed-solid volume. |
| [cadMesh](CAD_CADMESH.md) | Produce an OBJ display mesh with smooth normals within each face. |
| [cadDrop](CAD_CADDROP.md) | Release one shape. |
| [cadClear](CAD_CADCLEAR.md) | Release all shapes of the current open. |
| [cadFaceAt](CAD_CADFACEAT.md) | Select an exact face from topology. |
| [cadPrismLimit](CAD_CADPRISMLIMIT.md) | Build an additive or subtractive prism feature to a limiting face. || [cadCircle](CAD_CADCIRCLE.md) | Construct an exact full circle as a closed wire. |
| [cadEllipse](CAD_CADELLIPSE.md) | Construct an exact elliptic wire. |
| [cadArc](CAD_CADARC.md) | Construct an exact circular arc. |
| [cadBezier](CAD_CADBEZIER.md) | Construct an exact polynomial Bezier wire. |
| [cadJoin](CAD_CADJOIN.md) | Join connected exact wires or edges. |
| [cadTranslate](CAD_CADTRANSLATE.md) | Translate an independent exact copy. |
| [cadRotate](CAD_CADROTATE.md) | Rotate an independent exact copy. |
| [cadScale](CAD_CADSCALE.md) | Uniformly scale an independent exact copy. |

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_native_module_close` | function | [include/flashvm/native_module.h:196](../include/flashvm/native_module.h#L196) |
| `fvm_native_module_export_count` | function | [include/flashvm/native_module.h:148](../include/flashvm/native_module.h#L148) |
| `fvm_native_module_open` | function | [include/flashvm/native_module.h:136](../include/flashvm/native_module.h#L136) |
| `fvm_native_module_register` | function | [include/flashvm/native_module.h:165](../include/flashvm/native_module.h#L165) |
| `FVM_NativeModule` | struct | [src/capi/native_module.cpp:20](../src/capi/native_module.cpp#L20) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
