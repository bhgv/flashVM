# CAD.mesh

[Русский](CAD_CADMESH.ru.md) · [CAD module](CAD_MODULE.md)

Produce an OBJ display mesh with smooth normals within each face.

`CAD.mesh(shape,linear,angular)`

Shape handle; linear deflection ≥1e-4 model units, angular deflection 0.01–π radians. Tessellates a copy; vertices/normals and oriented triangle faces returned as text, no disk access. Hard edges between BRep faces stay distinct.

## Result

UTF-8 OBJ text.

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
