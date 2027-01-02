# cadMesh

[Русский](CAD_CADMESH.ru.md) · [CAD module](CAD_MODULE.md)

Produce an OBJ display mesh with smooth normals within each face.

`cadMesh(shape,linear,angular)`

Shape handle; linear deflection ≥1e-4 model units, angular deflection 0.01–π radians. Tessellates a copy; vertices/normals and oriented triangle faces returned as text, no disk access. Hard edges between BRep faces stay distinct.

## Result

UTF-8 OBJ text.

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
