# SWF 10 · GroupElement

[English](AVM2_SWF10_GROUP_ELEMENT.md) · [ContentElement](AVM2_SWF10_CONTENT_ELEMENT.ru.md) · [ElementFormat](AVM2_SWF10_ELEMENT_FORMAT.ru.md) · [Исполняемый урок](../examples/actionscript/swf10_group_element/README.ru.md)

Закрытый нативный подкласс ContentElement составляет дерево текста, графики и других групп до раскладки. Применяется для форматированных абзацев, встроенного мультимедиа и редактируемого смешанного содержимого. Стили отдельных детей сохраняются, а не наследуются от группы. Формат группы описывает будущие границы между элементами; это не шейпинг строки. Класс и типизированный вектор допускаются в SWF 10 и выше.

## Создание и владение

```actionscript
GroupElement(elements:Vector.<ContentElement> = null,
    elementFormat:ElementFormat = null, eventMirror:EventDispatcher = null,
    textRotation:String = "rotate0")
```

Необязательный вектор копируется; дальнейшее изменение входного вектора не меняет порядок группы. Null или пустой ввод создаёт пустую группу. Каждый ребёнок — ненулевой конкретный ContentElement контекста владельца, свободный от группы или блока, без повторов и циклов. Не исходный поворот не может быть вложен на одном пути предков. Успешный конструктор блокирует переданный ElementFormat. Остальные аргументы сохраняют семантику [ContentElement](AVM2_SWF10_CONTENT_ELEMENT.ru.md). ArgumentError отклоняет неверные связи, поворот или число аргументов; несовместимые типы дают ошибку типа. Неуспешная операция не меняет существующее дерево и состояние блокировки стиля.

`elementCount:int` — только для чтения, число непосредственных детей. `rawText` соединяет исходные строки потомков (null даёт ноль единиц); `text` удаляет U+FDEF. Графика даёт один маркер. Оба свойства читают живое дерево; пустые группы возвращают пустые строки. Связь `groupElement` указывает на непосредственного родителя или null; `textBlock` и `textBlockBeginIndex` показывают [владеющий блок и логический индекс](AVM2_SWF10_TEXT_BLOCK.ru.md), либо null/-1 для свободного дерева. Родитель и закрытый вектор детей — сильные видимые GC ссылки. Удержание ребёнка удерживает родителя и соседей. После удаления всех внешних корней GC может освободить цикл.

## Методы

- [getElementAt](AVM2_GROUP_ELEMENT_GET_ELEMENT_AT.ru.md) — Получить непосредственного ребёнка в порядке вставки.
- [getElementAtCharIndex](AVM2_GROUP_ELEMENT_GET_ELEMENT_AT_CHAR_INDEX.ru.md) — Найти непосредственного ребёнка по исходной позиции UTF-16, включая маркеры графики. Вложенная группа возвращается целиком.
- [getElementIndex](AVM2_GROUP_ELEMENT_GET_ELEMENT_INDEX.ru.md) — Найти непосредственного ребёнка по идентичности объекта, не по равенству текста.
- [groupElements](AVM2_GROUP_ELEMENT_GROUP_ELEMENTS.ru.md) — Вставить новую группу вместо полуинтервала, сохраняя идентичность и порядок детей.
- [ungroupElements](AVM2_GROUP_ELEMENT_UNGROUP_ELEMENTS.ru.md) — Заменить вложенную группу её непосредственными детьми по порядку; старая группа становится пустой и отсоединённой.
- [mergeTextElements](AVM2_GROUP_ELEMENT_MERGE_TEXT_ELEMENTS.ru.md) — Соединить текст непустого полуинтервала в его первом TextElement.
- [splitTextElement](AVM2_GROUP_ELEMENT_SPLIT_TEXT_ELEMENT.ru.md) — Разделить текстовый лист на границе единиц UTF-16 и вставить новый лист сразу после него.
- [replaceElements](AVM2_GROUP_ELEMENT_REPLACE_ELEMENTS.ru.md) — Заменить полуинтервал свободными элементами содержимого, копируя входной вектор.
- [setElements](AVM2_GROUP_ELEMENT_SET_ELEMENTS.ru.md) — Заменить всех непосредственных детей снимком свободного типизированного вектора; null очищает группу.

## Общая C-архитектура

[Внутренний C90 заголовок](../src/avm2/content_group.h) · [fvm_fte_group_text](../src/avm2/content_group.h#L20) · [fvm_fte_group_at_char](../src/avm2/content_group.h#L41) · [fvm_fte_group_replace](../src/avm2/content_group.h#L33) · [fvm_fte_group_edit](../src/avm2/content_group.h#L66).

Входы C: контекст-владелец, удерживаемый GroupElement, указатель результата; для text visible=0/1; для at_char индекс UTF-16; для replace полуинтервал и удерживаемый типизированный вектор или null; для edit код [FVM_FTEGroupEdit](../src/avm2/content_group.h#L47) и границы/позиция из заголовка. [FVM_OK](../include/flashvm/flashvm.h#L44) публикует результат, [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) означает неверный ввод или отношения; [FVM_NOT_FOUND](../include/flashvm/flashvm.h#L49) у edit означает неверный диапазон. Исчерпание бюджета даёт [FVM_ERROR](../include/flashvm/flashvm.h#L45), памяти — [FVM_OUT_OF_MEMORY](../include/flashvm/flashvm.h#L46). При ошибке дерево и out не меняются. Вызов без callback или гостевого кода, не блокирует внешний поток. Интерпретатор и нативный JIT достигают одного адаптера.

[Хранилище](../src/avm2/content_storage.hpp) · [обход](../src/avm2/content_group_tree.cpp) · [редактирование](../src/avm2/content_group_edit.cpp) · [операции диапазона](../src/avm2/content_group_ranges.cpp) · [адаптер](../src/avm2/content_group_members.cpp) · [нативный тест](../tests/avm2_group_tree.cpp).

## Границы

[Нативная строка TextLine](AVM2_SWF10_TEXT_LINE.ru.md) поддерживает один лист и [однородную вложенную группу](AVM2_FTE_GROUP_LAYOUT.ru.md); межэлементное форматирование, смешанные стили и зеркальные события пока не реализованы. Границы split, пустая группа, перенос поворота/формата, userData, точные коды ArgumentError и исторический порядок проверок описывают контракт FlashVM, а не результат сверки с историческим Player. Сигнатуры сопоставлены с [открытым справочником GroupElement](https://airsdk.dev/reference/actionscript/3.0/flash/text/engine/GroupElement.html).

[Разные шрифты и размеры](AVM2_FTE_MIXED_FACES.ru.md) допустимы с общей политикой шейпинга. [Разные цвета и прозрачность](AVM2_FTE_MIXED_PAINT.ru.md) используют отдельные нативные контуры; другие смешанные политики пока открыты.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_ERROR` | enum constant | [include/flashvm/flashvm.h:45](../include/flashvm/flashvm.h#L45) |
| `fvm_fte_group_at_char` | function | [src/avm2/content_group.h:41](../src/avm2/content_group.h#L41) |
| `fvm_fte_group_edit` | function | [src/avm2/content_group.h:66](../src/avm2/content_group.h#L66) |
| `fvm_fte_group_replace` | function | [src/avm2/content_group.h:33](../src/avm2/content_group.h#L33) |
| `fvm_fte_group_text` | function | [src/avm2/content_group.h:20](../src/avm2/content_group.h#L20) |
| `FVM_FTEGroupEdit` | enum | [src/avm2/content_group.h:47](../src/avm2/content_group.h#L47) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_NOT_FOUND` | enum constant | [include/flashvm/flashvm.h:49](../include/flashvm/flashvm.h#L49) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_OUT_OF_MEMORY` | enum constant | [include/flashvm/flashvm.h:46](../include/flashvm/flashvm.h#L46) |
<!-- source-links:end -->
