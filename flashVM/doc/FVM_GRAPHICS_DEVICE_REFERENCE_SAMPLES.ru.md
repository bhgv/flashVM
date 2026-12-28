# fvm_graphics_device_reference_samples

[English](FVM_GRAPHICS_DEVICE_REFERENCE_SAMPLES.md) · [Концепция](GRAPHICS_MULTISAMPLE.ru.md)

```c
#include <flashvm/graphics_multisample.h>
unsigned int fvm_graphics_device_reference_samples(const FVM_GraphicsDevice *device);
```

Запросить число проб на пиксель текущей цели заимствованного `device`.
Возвращает 0 (null, потеря, нет настройки), 1 (однопробный backbuffer или
текстурная цель), 2/4/8 (нативная multisample backbuffer или текстурная цель CPU).
Для чтения поддержанной D24S8 умножить число на width×height×4; разрешённый
цвет остаётся по четыре байта на пиксель. Без callback, выделения и передачи
владения, синхронно в потоке владельца. Не переключает цель.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_graphics_device_reference_samples` | function | [include/flashvm/graphics_multisample.h:59](../include/flashvm/graphics_multisample.h#L59) |
| `FVM_GraphicsDevice` | struct | [src/capi/graphics_device_internal.h:61](../src/capi/graphics_device_internal.h#L61) |
<!-- source-links:end -->
