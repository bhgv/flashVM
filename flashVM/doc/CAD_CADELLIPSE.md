# cadEllipse

[Русский](CAD_CADELLIPSE.ru.md) · [CAD module](CAD_MODULE.md)

Construct an exact elliptic wire.

`cadEllipse(x,y,z,nx,ny,nz,major,minor,ax,ay,az)`

Center XYZ, nonzero normal, radii major ≥ minor > 0, and a nonzero major axis direction not parallel to the normal (projected onto the plane).

## Result

String: new opaque shape handle in the current open.

Load and register the trusted module using [`fvm_native_module_open`](../include/flashvm/native_module.h#L136) and [`fvm_native_module_register`](../include/flashvm/native_module.h#L165). Local synchronous stack callback; invalid parameters return INVALID_ARGUMENT, kernel failure ERROR and resource limit OUT_OF_MEMORY. See shared limits and lifecycle in the module overview.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_native_module_open` | function | [include/flashvm/native_module.h:136](../include/flashvm/native_module.h#L136) |
| `fvm_native_module_register` | function | [include/flashvm/native_module.h:165](../include/flashvm/native_module.h#L165) |
<!-- source-links:end -->
