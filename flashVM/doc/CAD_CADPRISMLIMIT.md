# CAD.prismLimit

The regression exercises removal between base faces, addition to a separate planar face and addition to a fitted curved B-spline face; this is not a guarantee for every possible limiting surface.

[Русский](CAD_CADPRISMLIMIT.ru.md) · [CAD module](CAD_MODULE.md)

Build an additive or subtractive prism feature to a limiting face.

`CAD.prismLimit(base,profile,sketch,until,dx,dy,dz,add[,from])`

Base shape, planar profile face, supporting sketch face, target face, nonzero direction, add=1 for fusion or 0 for cut, optional start limit face. The support must belong to the base or profile. Kernel requires compatible intersections.

## Result

String: new opaque shape handle in the current open.

Load and create an object from the trusted module using [`fvm_native_module_open`](../include/flashvm/native_module.h#L136) and [`fvm_native_module_object`](../include/flashvm/native_module.h#L196). Local synchronous stack callback; invalid parameters return INVALID_ARGUMENT, kernel failure ERROR and resource limit OUT_OF_MEMORY. See shared limits and lifecycle in the module overview.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_native_module_object` | function | [include/flashvm/native_module.h:196](../include/flashvm/native_module.h#L196) |
| `fvm_native_module_open` | function | [include/flashvm/native_module.h:136](../include/flashvm/native_module.h#L136) |
<!-- source-links:end -->
