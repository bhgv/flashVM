# fvm_stage3d_get_config

[English](FVM_STAGE3D_GET_CONFIG.md) · [Настройка](FVM_STAGE3D_CONFIGURE.ru.md) · [Архитектура](AVM2_STAGE3D.ru.md)

Получить текущую политику Stage3D без создания гостевых объектов, выделения памяти, вызова кода или изменения состояния.

## Синтаксис

```c
#include <flashvm/stage3d.h>
FVM_Result fvm_stage3d_get_config(FVM_Context *context, unsigned int *count, int *alpha);
```

Библиотека: flashvm.

## Параметры

- context: живой заимствованный контекст; ограничения потока владельца и жизненного цикла как у [fvm_stage3d_configure](FVM_STAGE3D_CONFIGURE.ru.md). Можно до загрузки SWF.
- count: обязательная записываемая переменная unsigned int, получает число плоскостей от 0 до 4, независимо от количества созданных устройств.
- alpha: обязательная отдельная записываемая переменная int, получает 0 (непрозрачный viewport) или 1 (source-over при выводе).

Память выходов принадлежит вызывающему; указатели не удерживаются. Оба результата действительны до следующей смены конфигурации, не являются дескрипторами или разрешениями на доступ.

## Результаты

- [`FVM_OK`](../include/flashvm/flashvm.h#L44): оба результата записаны.
- [`FVM_INVALID_ARGUMENT`](../include/flashvm/flashvm.h#L47): нулевой контекст/выходы, совпадающий адрес выходов либо запрещённая фаза. При ошибке оба результата неизменны.

## Пример C90

```c
unsigned int count = 0;
int alpha = 0;
FVM_Result status = fvm_stage3d_get_config(context, &count, &alpha);
if (status == FVM_OK)
{
    /* EN: Inspect policy, not hardware. RU: Политика, не аппаратный GPU. */
}
```

[Нативный тест](../tests/avm2_stage3d_draw.cpp) проверяет начальное значение, верхний предел и нулевое число. [Реализация](../src/capi/stage3d_c.cpp).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_Context` | struct | [src/core/runtime.hpp:381](../src/core/runtime.hpp#L381) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `fvm_stage3d_configure` | function | [include/flashvm/stage3d.h:71](../include/flashvm/stage3d.h#L71) |
| `fvm_stage3d_get_config` | function | [include/flashvm/stage3d.h:78](../include/flashvm/stage3d.h#L78) |
<!-- source-links:end -->
