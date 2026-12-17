# Опрос полноэкранного показа

[English](FVM_STAGE_SYNC_FULLSCREEN.md) · [Адаптер окна](FVM_STAGE_SET_FULLSCREEN_HOST.ru.md)

[`fvm_stage_sync_fullscreen`](../include/flashvm/stage_fullscreen.h#L64) из [flashvm/stage_fullscreen.h](../include/flashvm/stage_fullscreen.h)
опрашивает привязанное нативное окно и копирует данные в переданный
`FVM_StageFullscreenView *view`. Вызовите функцию с загруженным
`context` у владельца окна между вызовами сценариев. Функция
синхронно вызывает адаптер. ВМ не сохраняет указатель результата.

`active` сообщает о полноэкранном режиме. Если установлено `cropped`,
поля `x`, `y`, `width` и `height` описывают область в координатах
Stage. Рисуйте эту часть Stage и применяйте обратное преобразование
показа к событиям указателя. Без активной привязки и в фильмах AVM1
все поля нулевые. Если экран недоступен для опроса, используются
последние подтверждённые режим и область.

Функция возвращает [`FVM_OK`](../include/flashvm/flashvm.h#L44), [`FVM_INVALID_ARGUMENT`](../include/flashvm/flashvm.h#L47) при ошибочных
аргументах, недопустимом моменте вызова или неверных данных адаптера
либо [`FVM_OUT_OF_MEMORY`](../include/flashvm/flashvm.h#L46) при сбое выделения памяти. Другие ошибки
опроса возвращаются вызывающей стороне. Смена нативного режима
запрашивает обновление. [`fvm_stage_prepare_render`](../include/flashvm/stage.h#L111) доставляет ожидающее
FullScreenEvent до слушателей отрисовки, используя последний режим.

```c
result = fvm_stage_sync_fullscreen(context, &placement);
if (result == FVM_OK)
{
    result = fvm_stage_prepare_render(context);
}
```

Опрос замечает выход из полноэкранного режима по инициативе окна.
После успешной подготовки используйте скопированные параметры для
растра и ввода. См. [проекцию и размещение SDL](../frontend/common/sdl_window_stage.inc).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_OUT_OF_MEMORY` | enum constant | [include/flashvm/flashvm.h:46](../include/flashvm/flashvm.h#L46) |
| `fvm_stage_prepare_render` | function | [include/flashvm/stage.h:111](../include/flashvm/stage.h#L111) |
| `fvm_stage_sync_fullscreen` | function | [include/flashvm/stage_fullscreen.h:64](../include/flashvm/stage_fullscreen.h#L64) |
| `FVM_StageFullscreenView` | struct | [include/flashvm/stage_fullscreen.h:30](../include/flashvm/stage_fullscreen.h#L30) |
<!-- source-links:end -->
