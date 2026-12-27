# fvm_graphics_clip_shader_fill

[English](FVM_GRAPHICS_CLIP_SHADER_FILL.md) · [Обзор](AVM2_SWF10_GRAPHICS_SHADER_FILL.ru.md) · [Туториал AS3](../examples/actionscript/swf10_graphics_shader_fill/README.ru.md)

Заголовок: [flashvm/graphics_shader.h](../include/flashvm/graphics_shader.h).
Библиотека: flashvm, открытый ABI C90/C++98, с 0.2614.

Выбирает сохраняемый конечный PBJ Shader для нативного пера Graphics.
Встраиваемое приложение и типизированный диспетчер AS3 интерпретатора/JIT
используют один вход. Операция меняет стиль, но не геометрию или сам Shader.

```c
FVM_Result fvm_graphics_clip_shader_fill(FVM_Context *context, FVM_Object *clip,
    FVM_Object *shader, const FVM_Affine *matrix, int stroke, unsigned int swf_version);
```

| Параметр | Назначение |
|---|---|
| context | Обязательный живой контекст; вызов в его потоке владельца. |
| clip | Заимствованный нативный клип с состоянием рисования, того же контекста. |
| shader | Заимствованный непустой нативный Shader того же контекста. Для активного стиля выход из трёх (RGB) или четырёх (RGBA) каналов. |
| matrix | Необязательная заимствованная [FVM_Affine](../include/flashvm/path.h#L39) в локальных пикселях; null — единичная. Все шесть коэффициентов конечны и находятся в ±1 000 000, модуль определителя не меньше 1e-20. Копируется до публикации. |
| stroke | 0 — заливка формы, 1 — краска активной линии. Неактивная линия после проверки типа и матрицы остаётся неактивной, план не открывается. Другие значения запрещены. |
| swf_version | Версия SWF вызывающего ролика, не ниже 10. |

Операция проверяет план, числовые параметры и обязательные привязки текстур
до замены пера. Снимает программу, значения параметров, идентичность привязок
и матрицу. Удерживает управляемые изображения, но не отдельную постоянную копию
всех пикселей: при рисовании создаётся снимок их текущего содержимого.
Без вызова скрипта. Геометрия добавляется операциями
[контуров](FVM_GRAPHICS_CLIP_DRAW_PATH.ru.md) или [пакетов](FVM_GRAPHICS_CLIP_DRAW_DATA.ru.md).
Существующее нативное хранилище рисования/GC владеет опубликованным стилем.

| Результат | Значение |
|---|---|
| [FVM_OK](../include/flashvm/flashvm.h#L44) | Стиль выбран либо неактивная линия не изменилась. |
| [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) | Неверный контекст/тип, матрица, число каналов, отсутствующий или неверный вход либо состояние рисования. |
| [FVM_UNSUPPORTED](../include/flashvm/flashvm.h#L48) | SWF ниже 10 либо PBJ-план/вход вне поддерживаемого профиля. |
| [FVM_OUT_OF_MEMORY](../include/flashvm/flashvm.h#L46) | Ошибка выделения или предел нативного резерва. |
| [FVM_ERROR](../include/flashvm/flashvm.h#L45) | Общий бюджет исполнения/отмена либо числовая ошибка. |

При отказе перо неизменно. Последующая растеризация может независимо отказать
(например, если удерживаемая текстура уничтожена после выбора, возникла числовая
ошибка или достигнут предел работы/размера цели). Гостевой код и фоновые потоки
не запускаются. Запись в цель начинается после полного вычисления тайла.
Ограничения CPU представлены в [обзоре](AVM2_SWF10_GRAPHICS_SHADER_FILL.ru.md).
Сохраняйте заимствованные ссылки до конца вызова; не вызывайте между владельцами.
См. [реализацию стиля](../src/standard/shader_paint.cpp),
[растеризацию](../src/standard/shader_paint_render.cpp),
[типизированный вход](../src/avm2/graphics_shader.cpp) и
[API аффинной сетки](FVM_PBJ_NUMBER_GRID_RUN_AFFINE_RANGE.ru.md).

Для обратных проекций или областей выборки с маской используйте [C API отображаемых интервалов](FVM_PBJ_NUMBER_GRID_RUN_MAPPED_RANGE.ru.md); скрытые отсчёты продвигают интервал без исполнения PBJ и чтения текстур.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_Affine` | struct | [include/flashvm/path.h:39](../include/flashvm/path.h#L39) |
| `FVM_Context` | struct | [src/core/runtime.hpp:377](../src/core/runtime.hpp#L377) |
| `FVM_ERROR` | enum constant | [include/flashvm/flashvm.h:45](../include/flashvm/flashvm.h#L45) |
| `fvm_graphics_clip_shader_fill` | function | [include/flashvm/graphics_shader.h:29](../include/flashvm/graphics_shader.h#L29) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_Object` | struct | [src/core/runtime.hpp:230](../src/core/runtime.hpp#L230) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_OUT_OF_MEMORY` | enum constant | [include/flashvm/flashvm.h:46](../include/flashvm/flashvm.h#L46) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `FVM_UNSUPPORTED` | enum constant | [include/flashvm/flashvm.h:48](../include/flashvm/flashvm.h#L48) |
<!-- source-links:end -->
