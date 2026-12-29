# fvm_stage3d_configure_extended_reference

[English](FVM_STAGE3D_CONFIGURE_EXTENDED_REFERENCE.md) · [baselineExtended](AVM2_STAGE3D_EXTENDED.ru.md)

```c
FVM_Result fvm_stage3d_configure_extended_reference(FVM_Context *context, unsigned long byte_limit);
```

Ноль выключает расширенный профиль для будущих поколений. Ненулевой бюджет одного устройства 96..256 МиБ, не выше memory_limit_bytes (или стандартного лимита runtime). Применяется при обработке запроса; не изменяет живое устройство. Программный профиль не удовлетворяет аппаратному согласованию. Владелец VM вне исполнения гостя.

[Source / Исходник](../src/capi/stage3d_c.cpp) · [Test / Тест](../tests/avm2_stage3d_profile_matching.cpp).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_Context` | struct | [src/core/runtime.hpp:379](../src/core/runtime.hpp#L379) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `fvm_stage3d_configure_extended_reference` | function | [include/flashvm/stage3d.h:88](../include/flashvm/stage3d.h#L88) |
<!-- source-links:end -->
