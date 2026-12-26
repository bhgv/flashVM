# Навигация TextBlock по границам (SWF 10)

[English](AVM2_FTE_BOUNDARY.md) · [TextBlock](AVM2_SWF10_TEXT_BLOCK.ru.md) · [Атомы TextLine](AVM2_FTE_ATOMS.ru.md)

Курсор не должен попадать между суррогатными половинами дополнительного символа или внутрь составной графемы. Шейпинг также может объединять несколько отдельных скаляров. Навигация TextBlock использует сохранённые действительные интервалы атомов строк; поиск слов классифицирует весь исходный лист тем же алгоритмом Unicode и с той же локалью, что и компоновщик. Позиции не вычисляются из числа глифов, а перенос не превращается автоматически в начало нового слова.

## Вызовы ActionScript

Все четыре метода принадлежат экземпляру `flash.text.engine.TextBlock`. Параметр — позиция UTF-16, а не номер атома, глифа или байта.

| Сигнатура | Результат |
| --- | --- |
| `findNextAtomBoundary(afterCharIndex:int):int` | Ближайший сохранённый край атома или разделителя строго после позиции. |
| `findPreviousAtomBoundary(beforeCharIndex:int):int` | Ближайший такой край строго до позиции. |
| `findNextWordBoundary(afterCharIndex:int):int` | Следующая граница слова Unicode всего листа. |
| `findPreviousWordBoundary(beforeCharIndex:int):int` | Предыдущая граница слова Unicode всего листа. |

В допущенном профиле FlashVM вход находится во включительном интервале 0..content.length. Конечная позиция допустима; строгий поиск вперёд из конца или назад из нуля возвращает -1 при действительном покрытии строки. Отрицательная или слишком большая позиция вызывает RangeError. Пустая, не скомпонованная или недействительная область, в том числе поиск результата за пределами действительного префикса, вызывает Error. Начало и конец исходного листа включены в границы слов.

Операции не создают и не изменяют строки. Нативная инвалидизация, пользовательские метки validity, освобождённые и статические строки прерывают непрерывное действительное покрытие. В действительной раскладке CRLF за сформированной областью имеет края до и после пары, но не внутри. Мягкий перенос сам по себе не является границей слова. Поддержан горизонтальный профиль явно форматированного LTR TextElement или [однородной группы](AVM2_FTE_GROUP_LAYOUT.ru.md), не более 16 384 байтов UTF-8 / 4096 скаляров, с существующим шрифтовым бэкендом. Историческая точность поведения концов диапазона и ошибок ещё требует независимой проверки; здесь описан реализованный профиль, а не утверждение о полной исторической совместимости.

[Разные шрифты и размеры](AVM2_FTE_MIXED_FACES.ru.md) допустимы с общей политикой шейпинга. [Разные цвета и прозрачность](AVM2_FTE_MIXED_PAINT.ru.md) используют отдельные нативные контуры; другие смешанные политики пока открыты.

## Внутренний вход C90

Подключите [fte_boundary.h](../src/avm2/fte_boundary.h). Это не стабильный ABI для стороннего хоста.

`fvm_fte_block_boundary(context, block, index, kind, out)`

- `context`: живой контекст; вызов только в потоке владельца.
- `block`: заимствуемый удерживаемый нативный TextBlock этого контекста.
- `index`: знаковая позиция UTF-16 (от нуля до длины включительно).
- `kind`: [FVM_FTE_NEXT_ATOM](../src/avm2/fte_boundary.h#L17), [FVM_FTE_PREVIOUS_ATOM](../src/avm2/fte_boundary.h#L18), [FVM_FTE_NEXT_WORD](../src/avm2/fte_boundary.h#L19) или [FVM_FTE_PREVIOUS_WORD](../src/avm2/fte_boundary.h#L20).
- `out`: доступный для записи знаковый long; изменяется только при успехе.

[FVM_OK](../include/flashvm/flashvm.h#L44) записывает границу или -1; [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) означает неверный объект, вид операции или диапазон; [FVM_NOT_FOUND](../include/flashvm/flashvm.h#L49) — отсутствие действительного покрытия раскладки; [FVM_UNSUPPORTED](../include/flashvm/flashvm.h#L48) — иной профиль содержимого; [FVM_OUT_OF_MEMORY](../include/flashvm/flashvm.h#L46) и [FVM_ERROR](../include/flashvm/flashvm.h#L45) — отказ выделения или исчерпание бюджета работы. Входы заимствуются, новых гостевых ссылок не сохраняется, гостевых callback нет. Интерпретатор и JIT вызывают единый нативный адаптер.

## Пример и связанные исходники

Выполните [DeviceMetricsMovie](../examples/actionscript/swf10_font_metrics/README.ru.md): скомпонуйте A, дополнительный скаляр и CRLF; следующая граница после 2 — 3, после 3 — 5. Перенесите AAAA с шириной одного глифа; поиск слова отклоняет неполный префикс, затем находит 4 после компоновки последней строки. A с комбинируемым акутом остаётся одним атомом, а временная недействительная метка запрещает навигацию до восстановления.

[Навигация](../src/avm2/fte_boundary.cpp) · [Общий классификатор](../src/avm2/fte_unicode_boundaries.cpp) · [Нативный адаптер](../src/avm2/fte_line_methods.cpp) · [C-регрессия](../tests/avm2_fte_line_checks.hpp) · [Исторические сигнатуры](https://airsdk.dev/reference/actionscript/3.0/flash/text/engine/TextBlock.html).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_ERROR` | enum constant | [include/flashvm/flashvm.h:45](../include/flashvm/flashvm.h#L45) |
| `fvm_fte_block_boundary` | function | [src/avm2/fte_boundary.cpp:187](../src/avm2/fte_boundary.cpp#L187) |
| `FVM_FTE_NEXT_ATOM` | enum constant | [src/avm2/fte_boundary.h:17](../src/avm2/fte_boundary.h#L17) |
| `FVM_FTE_NEXT_WORD` | enum constant | [src/avm2/fte_boundary.h:19](../src/avm2/fte_boundary.h#L19) |
| `FVM_FTE_PREVIOUS_ATOM` | enum constant | [src/avm2/fte_boundary.h:18](../src/avm2/fte_boundary.h#L18) |
| `FVM_FTE_PREVIOUS_WORD` | enum constant | [src/avm2/fte_boundary.h:20](../src/avm2/fte_boundary.h#L20) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_NOT_FOUND` | enum constant | [include/flashvm/flashvm.h:49](../include/flashvm/flashvm.h#L49) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_OUT_OF_MEMORY` | enum constant | [include/flashvm/flashvm.h:46](../include/flashvm/flashvm.h#L46) |
| `FVM_UNSUPPORTED` | enum constant | [include/flashvm/flashvm.h:48](../include/flashvm/flashvm.h#L48) |
<!-- source-links:end -->
