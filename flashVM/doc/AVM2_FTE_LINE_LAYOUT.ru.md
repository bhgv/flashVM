# Нативная компоновка строки FTE (R08)

[English](AVM2_FTE_LINE_LAYOUT.md) · [Справочник API](API_INDEX.ru.md) · [TextBlock](AVM2_SWF10_TEXT_BLOCK.ru.md) · [ElementFormat](AVM2_SWF10_ELEMENT_FORMAT.ru.md) · [воспроизводимый урок](../examples/actionscript/swf10_font_metrics/README.ru.md)

Логическое содержимое в UTF-16 и нарисованный контур — разные вещи. Дополнительный скаляр занимает две единицы UTF-16, CRLF — две единицы без глифа, табуляция продвигает перо к позиции без контура, а ширина контура обычно меньше продвижения глифа. Нативный компоновщик сохраняет все эти различия. Он принимает TextElement с явным форматом или [однородную вложенную группу](AVM2_FTE_GROUP_LAYOUT.ru.md) и выдаёт независимый геометрический снимок одной строки относительно базовой линии. Текущий [адаптер TextBlock](AVM2_SWF10_TEXT_LINE.ru.md) публикует снимок в узел сцены только после успешной компоновки.

[Разные шрифты и размеры](AVM2_FTE_MIXED_FACES.ru.md) допустимы с общей политикой шейпинга. [Разные цвета и прозрачность](AVM2_FTE_MIXED_PAINT.ru.md) используют отдельные нативные контуры; другие смешанные политики пока открыты.

Это **внутренний интерфейс, совместимый с C90**, не новый экспорт стабильного SDK и сам по себе не объект ActionScript TextLine. Переиспользуются настоящий поиск шрифта, шейпинг, разбиение строк, табуляция и операции с контурами. Интерпретатор и нативный JIT создают одинаковые управляемые записи TextElement и ElementFormat; хост может читать их через единый C-интерфейс без гостевого вызова.

## Интерфейсы

### fvm_fte_font_request

Заголовок: [fte_font_request.h](../src/avm2/fte_font_request.h). Параметры:

- `context`: действующий контекст VM вызывающего.
- `format`: удерживаемый ElementFormat этого контекста.
- `out`: свободная выходная запись. При успехе содержит имя семейства с длиной, маску bold/italic, выбор device/CFF и размер в пикселях.

Строка заимствует описание шрифта из удерживаемого формата. Сохраняйте формат неизменным и достижимым до возврата потребителя. Функция не выделяет память, не ищет шрифт и не вызывает гостевой код. При ошибке выход неизменен.

### fvm_avm2_open_fte_font

Заголовок: [font_lookup.h](../src/avm2/font_lookup.h). Принимает context, заимствованный movie, семейство с длиной, маску начертания ([`FVM_TEXT_FONT_BOLD`](../include/flashvm/standard_text.h#L11), [`FVM_TEXT_FONT_ITALIC`](../include/flashvm/standard_text.h#L12)), embedded (0=device, 1=CFF), pixels в (0,4096] и указатель результата. Поиск совпадает с `getFontMetrics`: локальный/зарегистрированный CFF либо точный системный шрифт, зарегистрированный хостом. Без автообнаружения и подстановки начертаний. При успехе вызывающий владеет независимым `FVM_Font *` и освобождает его [`fvm_font_destroy`](../include/flashvm/font.h#L69). Нет шрифта — [`FVM_NOT_FOUND`](../include/flashvm/flashvm.h#L49), выключена поддержка шрифтов — [`FVM_UNSUPPORTED`](../include/flashvm/flashvm.h#L48). Ошибки аргументов, бюджета и памяти передаются. При ошибке выход неизменен.

### fvm_fte_compose_line

Заголовок: [fte_line_layout.h](../src/avm2/fte_line_layout.h).

| Параметр | Назначение |
| --- | --- |
| `context`, `movie` | Поток владельца и удерживаемый фильм его контекста. |
| `element` | Удерживаемый TextElement со строкой с длиной и явным заблокированным ElementFormat. |
| `start` | Смещение в UTF-16 внутри листа, не в байтах; граница скаляра, не внутри CRLF. |
| `width` | Конечная логическая ширина 0–1 000 000 пикселей. |
| `fit` | 0 отклоняет слишком широкий первый графемный кластер; 1 допускает его ради продвижения. |
| `out` | Свободная выходная память; при успешной строке передаётся новый контур. |

[`FVM_OK`](../include/flashvm/flashvm.h#L44) означает, что выход записан. Отдельно проверяйте `outcome`:

| Исход | Значение |
| --- | --- |
| [`FVM_FTE_LINE_SUCCESS`](../src/avm2/fte_line_layout.h#L22) | Одна строка; `begin` и `length` считают потреблённые единицы UTF-16 с жёстким переносом. Контур принадлежит вызывающему (может быть пуст). |
| [`FVM_FTE_LINE_COMPLETE`](../src/avm2/fte_line_layout.h#L23) | Остатка текста нет, контура нет. |
| [`FVM_FTE_LINE_INSUFFICIENT_WIDTH`](../src/avm2/fte_line_layout.h#L24) | Первая строка не помещается, контура нет, ничего не потреблено. |

Запись успешной строки содержит логическое продвижение (с пробелами), заданную ширину, ascent, descent, leading, RGB, alpha и признак табуляции. y=0 контура — латинская базовая линия; x=0 — левая логическая граница. Ссылок на VM, раскладку или открытый шрифт нет. Освобождайте контур через [`fvm_fte_line_layout_dispose`](AVM2_FTE_MIXED_PAINT.ru.md#нативный-api-c90) даже если он пуст; не перезаписывайте принадлежащий вам контур вторым результатом. Компоновщик не меняет лист, не присоединяет объект сцены и не вызывает гостевой код.

Нативные отказы сохраняют выход неизменным: [`FVM_INVALID_ARGUMENT`](../include/flashvm/flashvm.h#L47) (чужой владелец, неверное смещение или ширина), [`FVM_UNSUPPORTED`](../include/flashvm/flashvm.h#L48) (не допущены профиль, текст или стиль), [`FVM_NOT_FOUND`](../include/flashvm/flashvm.h#L49) (нет точного шрифта), [`FVM_ERROR`](../include/flashvm/flashvm.h#L45) (исчерпана работа), [`FVM_OUT_OF_MEMORY`](../include/flashvm/flashvm.h#L46). Полный проход по тексту и выходным глифам учитывается в общем бюджете исполнения; у Unicode/шейпинга есть собственные пределы скаляров, глифов, пробного шейпинга.

## Последовательность вызовов

Пример [DeviceMetricsMovie.as](../examples/actionscript/swf10_font_metrics/DeviceMetricsMovie.as) создаёт явный заблокированный формат и сохраняет текстовый лист. Нативный тест получает лист из настоящего документа, удерживает, запускает GC, вызывает компоновщик. Для оригинального тестового CFF при 20 px первая строка содержит A, дополнительный символ и CRLF: пять единиц UTF-16, продвижение 24, ascent 16, descent 4. Вторая содержит кириллическую Б, табуляцию и A: три единицы, продвижение 48. Ширина пять отклоняет первый глиф, если не задан fit; смещение внутри суррогатной пары или CRLF отклоняется. Независимые контуры после уничтожения временной раскладки поддерживают hit-test и рисование существующим векторным бэкендом.

Минимальный код в потоке владельца с заранее удерживаемыми фильмом и элементом:

```c
FVM_FTELineLayout line;
FVM_Result status = fvm_fte_compose_line(context, movie,
    element, 0, 100.0, 0, &line);
if (status == FVM_OK && line.outcome == FVM_FTE_LINE_SUCCESS)
{
    /* Использовать line.path относительно базовой линии, при нужде скопировать. */
    fvm_fte_line_layout_dispose(&line);
}
```

[Нативные проверки](../tests/avm2_fte_line_checks.hpp) демонстрируют владение, отказы, GC и растровую проверку. [Поиск шрифта](../src/avm2/font_lookup.cpp) · [единые селекторы](../src/avm2/fte_font_request.cpp) · [допуск стиля](../src/avm2/fte_line_style.cpp) · [компоновщик](../src/avm2/fte_line_layout.cpp).

## Допущенный профиль и оставшиеся работы

- Явно форматированный TextElement или [однородная группа](AVM2_FTE_GROUP_LAYOUT.ru.md), один точный шрифт; горизонтальная латинская базовая линия, LTR или [bidi с контекстом абзаца](AVM2_FTE_ATOMS.ru.md), необязательные лигатуры common/none, кернинг on/off, трекинг и смещение базовой линии по умолчанию, шейпинг с локалью и [табуляция START/CENTER/END/DECIMAL](AVM2_FTE_START_TABS.ru.md) с шагом 36 px или явными позициями. Контуры используют существующий векторный конвейер без хинтинга; попиксельное совпадение с Adobe CFF grid fitting не заявляется.
- Лист ограничен 16 384 байтами UTF-8 / 4 096 скалярами Unicode. Одиночные суррогаты, разорванные границы и неподдержанные раскладка/форматирование отклоняются вместо поддельных глифов. Одношрифтовый компоновщик вычисляет контекст всего текущего абзаца и копирует одну строку; инкрементального кэша пока нет. Смешанные стили пока используют ограниченную раскладку остатка.
- [TextLine и цепочка блока](AVM2_SWF10_TEXT_LINE.ru.md) используют компоновщик; [атомы и границы слов](AVM2_FTE_ATOMS.ru.md) теперь выделяются из той же сформированной раскладки. Навигация всего блока и однородные группы поддержаны; далее: смешанные форматы, графика, сложные профили и зеркала.
- [SpaceJustifier](AVM2_FTE_SPACE_JUSTIFIER.ru.md) использует тот же компоновщик; режимы allButLast/allIncludingLast допустимы для допустимых шрифтовых и цветовых участков с обязательными разрывами, без табуляции.
- R08 ещё не принят: этот независимый C-интерфейс используется нативными строками, но не закрывает FTE полностью.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_avm2_open_fte_font` | function | [src/avm2/font_lookup.cpp:241](../src/avm2/font_lookup.cpp#L241) |
| `FVM_ERROR` | enum constant | [include/flashvm/flashvm.h:45](../include/flashvm/flashvm.h#L45) |
| `FVM_Font` | struct | [src/capi/font_face.hpp:17](../src/capi/font_face.hpp#L17) |
| `fvm_font_destroy` | function | [include/flashvm/font.h:69](../include/flashvm/font.h#L69) |
| `fvm_fte_compose_line` | function | [src/avm2/fte_line_layout.cpp:437](../src/avm2/fte_line_layout.cpp#L437) |
| `fvm_fte_font_request` | function | [src/avm2/fte_font_request.cpp:14](../src/avm2/fte_font_request.cpp#L14) |
| `FVM_FTE_LINE_COMPLETE` | enum constant | [src/avm2/fte_line_layout.h:23](../src/avm2/fte_line_layout.h#L23) |
| `FVM_FTE_LINE_INSUFFICIENT_WIDTH` | enum constant | [src/avm2/fte_line_layout.h:24](../src/avm2/fte_line_layout.h#L24) |
| `fvm_fte_line_layout_dispose` | function | [src/avm2/fte_line_layout.h:102](../src/avm2/fte_line_layout.h#L102) |
| `FVM_FTE_LINE_SUCCESS` | enum constant | [src/avm2/fte_line_layout.h:22](../src/avm2/fte_line_layout.h#L22) |
| `FVM_FTELineLayout` | struct | [src/avm2/fte_line_layout.h:30](../src/avm2/fte_line_layout.h#L30) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_NOT_FOUND` | enum constant | [include/flashvm/flashvm.h:49](../include/flashvm/flashvm.h#L49) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_OUT_OF_MEMORY` | enum constant | [include/flashvm/flashvm.h:46](../include/flashvm/flashvm.h#L46) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `FVM_TEXT_FONT_BOLD` | macro / define | [include/flashvm/standard_text.h:11](../include/flashvm/standard_text.h#L11) |
| `FVM_TEXT_FONT_ITALIC` | macro / define | [include/flashvm/standard_text.h:12](../include/flashvm/standard_text.h#L12) |
| `FVM_UNSUPPORTED` | enum constant | [include/flashvm/flashvm.h:48](../include/flashvm/flashvm.h#L48) |
<!-- source-links:end -->
