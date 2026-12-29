# fvm_fte_compose_line_justified

[English](FVM_FTE_COMPOSE_LINE_JUSTIFIED.md) · [SpaceJustifier](AVM2_FTE_SPACE_JUSTIFIER.ru.md) · [Базовая компоновка](AVM2_FTE_LINE_LAYOUT.ru.md) · [Владение атомами](AVM2_FTE_ATOMS.ru.md)

Скомпоновать независимую первую строку выбранной межсловной политикой.
Внутренний C90 ABI в [fte_atoms.h](../src/avm2/fte_atoms.h), линковка с FlashVM.
Не стабильный внешний SDK-интерфейс.

```c
FVM_Result fvm_fte_compose_line_justified(FVM_Context *context,
    const struct FVM_AVM2Movie *movie, FVM_Object *element,
    size_t start, double width, int fit, int mode,
    FVM_FTELineLayout *out, FVM_FTEAtomTable **atoms);
```

| Аргумент | Контракт |
|---|---|
| context, movie | Живые соответствующие контекст и фильм в потоке владельца. |
| element | Удерживаемый TextElement либо стилизованный GroupElement того же контекста с явным заблокированным форматом и доступным точным шрифтом. |
| start | Включительная начальная граница скаляра UTF-16 остатка текста. |
| width | Конечное число пикселей в [0, 1000000]. |
| fit | 0: отказ, если первый графемный кластер слишком широк; 1: допустить его для продвижения. |
| mode | [FVM_FTE_JUSTIFY_NONE](../src/avm2/fte_atoms.h#L92) (0), [FVM_FTE_JUSTIFY_NONFINAL](../src/avm2/fte_atoms.h#L93) (1), [FVM_FTE_JUSTIFY_ALL](../src/avm2/fte_atoms.h#L94) (2). Допустим горизонтальный LTR с точными шрифтами, участками шрифта/краски и общей политикой шейпинга, без табуляции. NONFINAL растягивает также строку перед разрывом, если далее есть текст. |
| out, atoms | Не-null свободная память выхода; при успешной замене не передавать существующие собственные дескрипторы. |

При [FVM_OK](../include/flashvm/flashvm.h#L44) проверить outcome: SUCCESS передаёт собственный снимок контура и
красок плюс таблицу атомов; COMPLETE или INSUFFICIENT_WIDTH не передают
дескрипторы. Поля `advance` и `unjustified_advance` — фактическая и естественная
логические ширины. [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) — неверные дескрипторы, диапазон или режим;
[FVM_UNSUPPORTED](../include/flashvm/flashvm.h#L48) — неподдержанный профиль/предел или отсутствие шрифтового бэкенда;
[FVM_NOT_FOUND](../include/flashvm/flashvm.h#L49) — отсутствует точный шрифт. Ошибки работы и выделения передаются
как [FVM_ERROR](../include/flashvm/flashvm.h#L45) / [FVM_OUT_OF_MEMORY](../include/flashvm/flashvm.h#L46). При ошибке оба выхода неизменны.

Без гостевого кода, изменения цепочки или управляемых ссылок в снимке.
В потоке владельца заимствовать ввод до возврата; независимые контуры и атомы
затем можно читать отдельно. Освобождать [fvm_fte_line_layout_dispose](../src/avm2/fte_line_layout.h#L102) и
[fvm_fte_atom_table_destroy](../src/avm2/fte_atoms.h#L138) после завершения чтения.

В [реальном C-вызове](../tests/avm2_fte_justify.cpp) показано удержание и
освобождение. [Туториал AS3](../examples/actionscript/swf10_space_justifier/README.ru.md)
собирает исходный шрифт и компилирует фильм с помощью ASC.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_AVM2Movie` | struct | [src/avm2/initializer.hpp:377](../src/avm2/initializer.hpp#L377) |
| `FVM_Context` | struct | [src/core/runtime.hpp:379](../src/core/runtime.hpp#L379) |
| `FVM_ERROR` | enum constant | [include/flashvm/flashvm.h:45](../include/flashvm/flashvm.h#L45) |
| `fvm_fte_atom_table_destroy` | function | [src/avm2/fte_atoms.h:138](../src/avm2/fte_atoms.h#L138) |
| `fvm_fte_compose_line_justified` | function | [src/avm2/fte_atoms.h:113](../src/avm2/fte_atoms.h#L113) |
| `FVM_FTE_JUSTIFY_ALL` | enum constant | [src/avm2/fte_atoms.h:94](../src/avm2/fte_atoms.h#L94) |
| `FVM_FTE_JUSTIFY_NONE` | enum constant | [src/avm2/fte_atoms.h:92](../src/avm2/fte_atoms.h#L92) |
| `FVM_FTE_JUSTIFY_NONFINAL` | enum constant | [src/avm2/fte_atoms.h:93](../src/avm2/fte_atoms.h#L93) |
| `fvm_fte_line_layout_dispose` | function | [src/avm2/fte_line_layout.h:102](../src/avm2/fte_line_layout.h#L102) |
| `FVM_FTEAtomTable` | struct | [src/avm2/fte_atoms_snapshot.hpp:13](../src/avm2/fte_atoms_snapshot.hpp#L13) |
| `FVM_FTELineLayout` | struct | [src/avm2/fte_line_layout.h:30](../src/avm2/fte_line_layout.h#L30) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_NOT_FOUND` | enum constant | [include/flashvm/flashvm.h:49](../include/flashvm/flashvm.h#L49) |
| `FVM_Object` | struct | [src/core/runtime.hpp:232](../src/core/runtime.hpp#L232) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_OUT_OF_MEMORY` | enum constant | [include/flashvm/flashvm.h:46](../include/flashvm/flashvm.h#L46) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `FVM_UNSUPPORTED` | enum constant | [include/flashvm/flashvm.h:48](../include/flashvm/flashvm.h#L48) |
<!-- source-links:end -->
