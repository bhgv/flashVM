# fvm_text_layout_line_unjustified_advance

[English](FVM_TEXT_LAYOUT_LINE_UNJUSTIFIED_ADVANCE.md) · [Раскладка](TEXT_LAYOUT.ru.md) · [Выравнивание](TEXT_JUSTIFY.ru.md) · [FTE](AVM2_FTE_SPACE_JUSTIFIER.ru.md)

Прочитать естественную логическую ширину строки в пикселях до межсловного
растяжения. Подключить [flashvm/text_layout.h](../include/flashvm/text_layout.h)
и линковать FlashVM.

```c
FVM_Result fvm_text_layout_line_unjustified_advance(
    const FVM_TextLayout *layout, size_t index, double *out);
```

- layout: не-null заимствованная успешная неизменяемая раскладка; сохранять её живой.
- index: индекс строки от нуля, меньше line_count.
- out: доступный на запись double, ничем не владеет.

[FVM_OK](../include/flashvm/flashvm.h#L44) записывает естественную ширину. Концевые U+0020, для которых
выравниватель обнуляет продвижение, не учитываются. Для иных выравниваний
ширина совпадает с advance строки. [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) оставляет out
неизменным при null или неверном индексе. Без выделения, гостевого вызова,
изменения входа и блокирующего ввода-вывода. Параллельное чтение неизменяемой
раскладки допустимо до освобождения владельцем; вызывающий согласует срок жизни.

В собственном тестовом шрифте 40px A и V дают по 24px, пробел 12px.
При выравнивании с шириной 90px естественная ширина "A V" — 60px,
а фактическая в [FVM_TEXT_ALIGN_JUSTIFY_ALL](../include/flashvm/text_layout.h#L29) — 90px. [Тест C](../tests/text_layout_justify_all.c)
проверяет оба режима, позиции и неизменность ошибочного выхода.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `FVM_TEXT_ALIGN_JUSTIFY_ALL` | enum constant | [include/flashvm/text_layout.h:29](../include/flashvm/text_layout.h#L29) |
| `fvm_text_layout_line_unjustified_advance` | function | [include/flashvm/text_layout.h:200](../include/flashvm/text_layout.h#L200) |
| `FVM_TextLayout` | struct | [src/capi/text_layout_snapshot.inc:16](../src/capi/text_layout_snapshot.inc#L16) |
<!-- source-links:end -->
