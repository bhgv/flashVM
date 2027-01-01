# fvm_stage_set_display_scale

**0.3060.** [Context3D.maxBackBufferWidth / maxBackBufferHeight](AVM2_CONTEXT3D_BUFFER_LIMITS.ru.md). Пределы по осям действуют с FP15 и принадлежат конкретному контексту.

[English](FVM_STAGE_SET_DISPLAY_SCALE.md) · [R30](SWF29_SUBSET.ru.md#scale) · [API](API_INDEX.ru.md)

```c
FVM_Result fvm_stage_set_display_scale(FVM_Context *context, double density, double zoom);
```

Вызывать на потоке владельца вне гостевого кода, до загрузки или между кадрами. В заимствованном контексте остаются два независимых положительных конечных коэффициента с начальным значением 1. Хост передаёт плотность физических пикселей на логическую единицу при обычном масштабе и отдельно масштаб браузера. Для настольного окна второй коэффициент равен 1. Логический размер задаётся через [fvm_stage_set_viewport](../include/flashvm/stage.h#L44), вывод и ввод используют [fvm_host_stage_transform](FVM_HOST_STAGE_TRANSFORM.ru.md). Этот вызов не меняет систему координат.

```c
/* RU: Плотность 150%, масштаб браузера 125%, один раз при изменении. */
FVM_Result status = fvm_stage_set_display_scale(context, 1.5, 1.25);
```

Для каждого [подключённого слоя](AVM2_CONTEXT3D_CONFIGURE_BACK_BUFFER.ru.md) CPU умножает исходные размеры на выбранные коэффициенты и округляет один раз до ближайшего целого, половину вверх, минимум один пиксель. Для слоя 4 на 3 с обоими флагами получится 8 на 6. Погрешность не накапливается. При прежнем физическом размере сохраняются пиксели и привязки текстур. При новом размере заменяются front, back, цвета выборок и необязательная D24S8 как при новой настройке. Текстуры и программы остаются на устройстве.

[FVM_OK](../include/flashvm/flashvm.h#L44) означает успех или отсутствие изменений. [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) возвращается при недопустимом контексте, повторном входе, неположительных или неконечных коэффициентах и выходе за предел размеров. [FVM_OUT_OF_MEMORY](../include/flashvm/flashvm.h#L46) означает нехватку памяти или превышение бюджета устройства. Ошибка до публикации освобождает все подготовленные буферы и сохраняет слои и оба коэффициента. На время подготовки старая и новая память сосуществуют. Вызывающему память не передаётся.

Публикация запрашивает перерисовку. Только изменение масштаба браузера синхронно посылает существующей Stage невсплывающее событие browserZoomChange. Слушатель видит новые размеры. Его ошибка возвращается после публикации. Менять масштаб из обработчика нельзя. Новый Context3D не наследует флаги разрешения.

[Объявление](../include/flashvm/stage.h) · [Реализация](../src/capi/stage3d_c.cpp) · [Резервирование](../src/capi/graphics_depth.c) · [Исполняемый пример](../tests/avm2_stage3d_zoom.cpp)

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_Context` | struct | [src/core/runtime.hpp:382](../src/core/runtime.hpp#L382) |
| `fvm_host_stage_transform` | function | [include/flashvm/host.h:38](../include/flashvm/host.h#L38) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_OUT_OF_MEMORY` | enum constant | [include/flashvm/flashvm.h:46](../include/flashvm/flashvm.h#L46) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `fvm_stage_set_display_scale` | function | [include/flashvm/stage.h:54](../include/flashvm/stage.h#L54) |
| `fvm_stage_set_viewport` | function | [include/flashvm/stage.h:44](../include/flashvm/stage.h#L44) |
<!-- source-links:end -->
