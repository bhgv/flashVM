# fvm_fte_compose_line_aligned_tabs

[English](FVM_FTE_COMPOSE_LINE_ALIGNED_TABS.md) · [Табуляция](AVM2_FTE_START_TABS.ru.md) · [Компоновка](AVM2_FTE_LINE_LAYOUT.ru.md)

Скомпоновать независимую первую TextLine и таблицу атомов по логическим
продвижениям сформированных полей между табуляциями. Внутренний вход C90
в [fte_atoms.h](../src/avm2/fte_atoms.h) общий для адаптера TextBlock,
интерпретатора и JIT; не отдельный устанавливаемый публичный ABI.

## Синтаксис

```c
FVM_Result fvm_fte_compose_line_aligned_tabs(
    FVM_Context *context, const struct FVM_AVM2Movie *movie,
    FVM_Object *element, size_t start, double width, int fit,
    const double *stops, const FVM_TextTabAlignment *alignments,
    size_t count, double offset, FVM_FTELineLayout *out,
    FVM_FTEAtomTable **atoms);
```

## Аргументы

| Аргумент | Назначение |
| --- | --- |
| context, movie | Живые контекст и фильм одного владельца, как у базового компоновщика. |
| element | Удерживаемый TextElement или допустимый стилизованный GroupElement этого контекста. |
| start | Индекс UTF-16 на границе скаляра, не разделять CRLF. |
| width, fit | Доступная ширина 0–1 000 000 px; fit 0 отклоняет слишком широкую первую графему, 1 допускает её. |
| stops, count | Заимствованные конечные строго возрастающие позиции [0,1 000 000] px, от 0 до 64 записей. Null — только при count=0. |
| alignments | Null означает START для всей сетки; иначе параллельный массив из count описаний. |
| offset | Независимое смещение начала сетки, от –1 000 000 до +1 000 000 px. Сам объект TextLine не перемещается. |
| out, atoms | Свободная выходная память и указатель для дескриптора, оба обязательны. |

[Описание](../src/capi/text_layout_tab_alignment.h) содержит числовую
привязку ([`FVM_TEXT_TAB_START`](../src/capi/text_layout_tab_alignment.h#L16), [`FVM_TEXT_TAB_CENTER`](../src/capi/text_layout_tab_alignment.h#L17), [`FVM_TEXT_TAB_END`](../src/capi/text_layout_tab_alignment.h#L18),
[`FVM_TEXT_TAB_DECIMAL`](../src/capi/text_layout_tab_alignment.h#L19)). Для DECIMAL token — строка корректного UTF-8 не
длиннее [`FVM_TEXT_TAB_MAX_TOKEN_BYTES`](../src/capi/text_layout_tab_alignment.h#L9) (64) байтов; token_size считает байты,
не единицы UTF-16. Null при нуле байтов и пустой токен означают конец.
Встроенный NUL, табуляция и обязательные разделители отклоняются. Для других
привязок нужны null token и нулевая длина. Записи и токены заимствованы только
до возврата, в выходе не сохраняются.

## Результат, владение и ошибки

[`FVM_OK`](../include/flashvm/flashvm.h#L44) передаёт независимый контур, возможные участки краски и таблицу атомов
при успешной компоновке строки. COMPLETE и INSUFFICIENT_WIDTH не передают
собственных дескрипторов. Освобождать строку через [`fvm_fte_line_layout_dispose`](../src/avm2/fte_line_layout.h#L102),
таблицу через [`fvm_fte_atom_table_destroy`](../src/avm2/fte_atoms.h#L138), независимо. Ошибка не меняет оба
выходных места. [`FVM_INVALID_ARGUMENT`](../include/flashvm/flashvm.h#L47) — неверные дескрипторы, сетка, привязка
или токен. [`FVM_UNSUPPORTED`](../include/flashvm/flashvm.h#L48) — неподдержанный стиль/кластер, предел
преобразованной позиции или работы; [`FVM_NOT_FOUND`](../include/flashvm/flashvm.h#L49) — отсутствует точный шрифт,
[`FVM_OUT_OF_MEMORY`](../include/flashvm/flashvm.h#L46) — отказ выделения. Прочие лимиты исполнения передаются из
базового компоновщика.

Вызывать в потоке владельца, удерживая управляемые входы до возврата.
Нет гостевых вызовов, изменений сцены, асинхронных действий или сохранения
заимствованного токена. Для компоновки нужны шрифты; профиль без шрифтов
возвращает [`FVM_UNSUPPORTED`](../include/flashvm/flashvm.h#L48) для иначе допустимого непустого источника.

## Геометрия и пример

Поле тянется от табуляции до следующей табуляции или конца пробной строки.
Привязка — ноль, половина логического продвижения, конечное перо либо
логическое перо первого точного совпадения токена. Не найденный токен
означает конечное перо. Если начало совпадения не имеет отдельного кластера
шейпинга, отклонить, а не угадывать позицию. Пропустить явную позицию,
которая ставит начало поля на текущее перо или позади него. После явных
позиций повторять START с шагом 36 px от последней позиции.

Для глифа A с продвижением 12 px строка A-tab-AA с CENTER в 40 без смещения
имеет продвижение табуляции 16, последующие буквы в 28 и 40, ширину 52.
С END начало 16 и ширина 40. См. [пример AS3 и проверки хоста после GC](../examples/actionscript/swf10_font_metrics/README.ru.md).
[Нативные проверки](../tests/avm2_fte_aligned_tab_checks.hpp) также проверяют
токен из кириллицы и латиницы, перекрытия, пустой и отсутствующий токен,
перенос и периодический хвост. Исторический Player для перекрытий,
отсутствующих токенов и начала продолжения пока не проверен.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_AVM2Movie` | struct | [src/avm2/initializer.hpp:375](../src/avm2/initializer.hpp#L375) |
| `FVM_Context` | struct | [src/core/runtime.hpp:378](../src/core/runtime.hpp#L378) |
| `fvm_fte_atom_table_destroy` | function | [src/avm2/fte_atoms.h:138](../src/avm2/fte_atoms.h#L138) |
| `fvm_fte_compose_line_aligned_tabs` | function | [src/avm2/fte_atoms.h:82](../src/avm2/fte_atoms.h#L82) |
| `fvm_fte_line_layout_dispose` | function | [src/avm2/fte_line_layout.h:102](../src/avm2/fte_line_layout.h#L102) |
| `FVM_FTEAtomTable` | struct | [src/avm2/fte_atoms_snapshot.hpp:13](../src/avm2/fte_atoms_snapshot.hpp#L13) |
| `FVM_FTELineLayout` | struct | [src/avm2/fte_line_layout.h:30](../src/avm2/fte_line_layout.h#L30) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_NOT_FOUND` | enum constant | [include/flashvm/flashvm.h:49](../include/flashvm/flashvm.h#L49) |
| `FVM_Object` | struct | [src/core/runtime.hpp:231](../src/core/runtime.hpp#L231) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_OUT_OF_MEMORY` | enum constant | [include/flashvm/flashvm.h:46](../include/flashvm/flashvm.h#L46) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `FVM_TEXT_TAB_CENTER` | enum constant | [src/capi/text_layout_tab_alignment.h:17](../src/capi/text_layout_tab_alignment.h#L17) |
| `FVM_TEXT_TAB_DECIMAL` | enum constant | [src/capi/text_layout_tab_alignment.h:19](../src/capi/text_layout_tab_alignment.h#L19) |
| `FVM_TEXT_TAB_END` | enum constant | [src/capi/text_layout_tab_alignment.h:18](../src/capi/text_layout_tab_alignment.h#L18) |
| `FVM_TEXT_TAB_MAX_TOKEN_BYTES` | macro / define | [src/capi/text_layout_tab_alignment.h:9](../src/capi/text_layout_tab_alignment.h#L9) |
| `FVM_TEXT_TAB_START` | enum constant | [src/capi/text_layout_tab_alignment.h:16](../src/capi/text_layout_tab_alignment.h#L16) |
| `FVM_TextTabAlignment` | struct | [src/capi/text_layout_tab_alignment.h:25](../src/capi/text_layout_tab_alignment.h#L25) |
| `FVM_UNSUPPORTED` | enum constant | [include/flashvm/flashvm.h:48](../include/flashvm/flashvm.h#L48) |
<!-- source-links:end -->
