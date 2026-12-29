# fvm_stage3d_configure_extended_reference

[Русский](FVM_STAGE3D_CONFIGURE_EXTENDED_REFERENCE.ru.md) · [baselineExtended](AVM2_STAGE3D_EXTENDED.md)

```c
FVM_Result fvm_stage3d_configure_extended_reference(FVM_Context *context, unsigned long byte_limit);
```

Zero disables the extended profile for future generations. Nonzero per-device budget 96..256 MiB, at most memory_limit_bytes (or the default runtime limit). Applies when a request is serviced; never mutates a live device. Software does not satisfy hardware matching. VM owner outside guest execution.

[Source / Исходник](../src/capi/stage3d_c.cpp) · [Test / Тест](../tests/avm2_stage3d_profile_matching.cpp).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_Context` | struct | [src/core/runtime.hpp:380](../src/core/runtime.hpp#L380) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `fvm_stage3d_configure_extended_reference` | function | [include/flashvm/stage3d.h:88](../include/flashvm/stage3d.h#L88) |
<!-- source-links:end -->
