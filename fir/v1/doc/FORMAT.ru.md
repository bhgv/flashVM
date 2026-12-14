# Формат FIR 1.0

[English](FORMAT.md). Здесь описано реализованное подмножество. Возможности из
предыдущего архитектурного предложения не считаются автоматически реализованными.
Грамматика Coco/R объединяет [сканер](../compiler/fir1.atg) и
[правила инструкций](../compiler/fir1-productions.atg).

## Версия, кодировка, комментарии

Первая физическая строка — точно `FIR 1.0`, затем LF или CRLF. Перед ней нет BOM,
пустых строк и комментариев. Расширение `.fir`; каталог `v1` обозначает основное
семейство, `1.0` в заголовке — точную грамматику. Неизвестная версия отклоняется
до разбора. Поддержка новой грамматики требует явного изменения читателя, даже
при увеличении младшего номера. Версия реализации 0.4.1 и версия FlashVM независимы.

UTF-8 проверяется во всём файле, включая комментарии; NUL и неверные последовательности
запрещены. `//` — до конца строки/файла. `/* ... */` — ненестинговый комментарий
с обязательным закрытием. В строках разделители комментариев являются текстом.
Escape: `\n`, `\r`, `\t`, `\"`, `\\`. Физический перевод строки и NUL внутри
строки запрещены; Unicode escape пока нет. Print/opt сохраняют смысл, но не исходные
комментарии: вместо них печатаются номера строк входного FIR. Полные source maps
и записи исходных переменных для отладчика ещё не реализованы.

## Модуль и управление

```text
FIR 1.0
module @decision
func @main() -> void {
^entry:
    %a: i32 = const.i32 6
    %b: i32 = const.i32 7
    %test: bool = i32.lt.signed %a, %b
    if %test, ^yes, ^no // первый адрес — true, второй — false
^yes:
    trace %a
    jump ^end
^no:
    trace %b
    jump ^end
^end:
    return
}
```

Реализована ровно одна `@main() -> void` без параметров. Первый записанный блок —
входной. У каждого блока уникальная метка и терминатор `if`, `jump` или `return`.
После терминатора инструкции до следующей метки запрещены. Все блоки достижимы.
`if` принимает bool и ровно два адреса. Обратные переходы возможны, но параметров
блоков, phi и вызовов функций пока нет. Компилятор 0.24 добавляет ограниченные
[bool-ячейки кадра](SHORT_CIRCUIT.ru.md), а не общие изменяемые числовые локальные
переменные; исходные циклы с индукционной переменной остаются отдельной работой.

`%` обозначает значение, `^` — блок, `@` — модуль/функцию. Имя начинается с
латинской буквы или `_`; далее допустимы также цифры и точки. Регистр важен.
Значение определяется один раз. Определение доминирует над каждым использованием;
в одном блоке оно должно предшествовать использованию. Ссылки на следующие метки разрешены.

## Реализованные операции

| Операция | Вход → результат | Смысл |
| --- | --- | --- |
| `const.i32 N` | → i32 | Десятичное целое от -2147483648 до 2147483647 |
| `const.f64 N` | → f64 | Конечный десятичный литерал; дробь и экспонента допустимы |
| `const.bool true/false` | → bool | Логическое значение |
| `const.string "text"` | → string | UTF-8 с описанными escape |
| `copy %a` | T → T | То же значение, включая идентичность обёртки канала |
| `i32.add.wrap %a, %b` | i32,i32 → i32 | Сложение по модулю 2^32, знаковый результат |
| `i32.sub.wrap %a, %b` | i32,i32 → i32 | Вычитание по модулю 2^32 |
| `i32.mul.wrap %a, %b` | i32,i32 → i32 | Точные младшие 32 бита произведения |
| `i32.lt.signed %a, %b` | i32,i32 → bool | Знаковое сравнение |
| `i32.eq %a, %b` | i32,i32 → bool | Равенство |
| `f64.add/sub/mul/div %a, %b` | f64,f64 → f64 | Три отдельные операции строгой вещественной арифметики |
| `as.add %a, %b` | scalar,scalar → any | Преобразования/конкатенация AVM1 Add2, SWF8 |
| `as.to_number %a` | scalar → f64 | AVM1 ToNumber, SWF8 |
| `as.to_boolean %a` | scalar → bool | Логическое значение AVM1, SWF8 |
| `as.local %a` | scalar → as.slot | Закрытая ячейка AVM1 с вычисленным начальным значением |
| `as.store %slot, %a` | as.slot,scalar → void | Заменить значение ячейки |
| `as.load %slot` | as.slot → any | Прочитать значение без преобразования |
| `as.lt/gt/le/ge %a, %b` | scalar,scalar → bool | Динамический порядок AVM1, неупорядоченные сравнения дают false |
| `as.eq/strict_eq %a, %b` | scalar,scalar → bool | Равенство AVM1 с преобразованием и без него |
| `trace %a` | scalar → void | ActionTrace: преобразование в строку, передача sink хоста |
| `if %c, ^yes, ^no` | bool → void | Два явных исхода |
| `jump ^block` | → void | Безусловный переход |
| `return` | → void | Завершение текущего блока top-level actions |

Результат записывается `%name: type = operation`. Scalar — i32/f64/bool/string/any,
исключая channel. Any пока создаётся динамическим сложением или receive; создания
произвольных объектов нет. Константы f64 конечны, но вычисления могут дать infinity,
NaN и отрицательный ноль. Fast-math не используется. Разбор чисел работает в
исходной C locale исполняемого файла.

## Уже существующее расширение каналов FlashVM

После `module` укажите `requires flashvm.channels`.

| Операция | Вход → результат | Вызов существующего API |
| --- | --- | --- |
| `limbo.chan_create` | → channel | `new Channel()`, неограниченная очередь |
| `limbo.chan_send %ch, %value` | channel,scalar → void | `ch.send(value)`, успешный true отбрасывается |
| `limbo.chan_recv %ch` | channel → any | `ch.recv()`, может блокироваться |
| `limbo.chan_close %ch` | channel → void | `ch.close()`, результат отбрасывается |

[Пример](../examples/channels/main.fir). Перед выполнением хост вызывает
`fvm_extensions_install(context)`. Генератор использует AVM1 CallMethod и готовое
расширение; новых opcode VM нет. Ошибки распространяются через выполнение AVM1.
Close не уничтожает канал; ссылками обёртки управляет VM. Настройка ёмкости,
типизированный receive, alt/select, spawn и графовые типы FIR пока не реализованы.
Наличие каналов в VM не означает готовность всех преобразований языка Limbo.
[API расширения](../../../flashVM/doc/ACTIONSCRIPT_EXTENSIONS.ru.md),
[ёмкость очередей](../../../flashVM/doc/CHANNEL_CAPACITY.ru.md).
В обычном проигрывателе без расширения этот профиль не работает.

## Эффекты и оптимизации

Порядок инструкций в блоке — порядок выполнения. Константы, copy и типизированная
арифметика/сравнения полны и не имеют наблюдаемых побочных эффектов в модели FIR.
Payload NaN и флаги исключений host FPU не являются наблюдаемым состоянием FIR.
Динамические сложение/преобразование, trace и каналы консервативно сохраняются.
Каналы могут выделять память, менять очередь, блокировать поток или завершаться
ошибкой. Проход не переставляет их через другие эффекты. Обработчики исключений,
invoke и явные токены эффектов ещё не входят в 1.0. Неизвестные операции запрещены.

## Представление и пределы

[Структуры C99](../include/fir.h) содержат индексы, без приватных указателей VM.
[Builder](../src/builder.c) проверяет границы каждого добавления. Пределы: вход
2 MiB; 4096 инструкций/значений; 256 блоков; написание токена не длиннее 255 байтов,
включая кавычки и escape строки. Буферы backend — по 2 MiB. Смещение AVM1-перехода
знаковое 16-битное; слишком дальний переход отклоняется. Trampoline пока нет.

Сгенерированный парсер имеет глобальное состояние: повторные вызовы сбрасывают состояние,
но требуют внешней сериализации. C99 API внутренний, стабильный embedding ABI
и двоичный файловый формат не обещаны. Формат обмена — текст. Ошибки синтаксиса,
типов, доминирования и диапазона backend не перезаписывают прежний результат.
Ошибка записи ОС всё ещё может оставить частичный выходной файл.

Таблица эффектов реализована в `optimiser/effects.c`: `FIR_READS_MEMORY`,
`FIR_WRITES_MEMORY`, `FIR_ALLOCATES`, `FIR_MAY_THROW`, `FIR_MAY_CALL_USER`,
`FIR_MAY_SUSPEND`. C API `fir_effects(op)` возвращает маску; неизвестный код
получает `FIR_ALL_EFFECTS`. Управляющие инструкции не имеют результата и
не удаляются DCE, даже при нулевой маске эффектов.

## Дополнительный синтаксис 0.4.1

После module разрешена необязательная пара `source_language as1|as2|as3|limbo`
и `source_semantics avm1_numeric|limbo_i32`; для AS нужна avm1_numeric, для Limbo —
limbo_i32. По отдельности, с неизвестным значением или несовместимой парой поля
отвергаются. Старый FIR без этих полей допустим; printer/optimizer сохраняют их.
Это provenance и профиль frontend, не реконструкция исходника и не переключатель
семантики opcodes. C API: `FirModule.source_language/source_semantics`; 0 означает
отсутствие полей. После изменения C-структур нужно пересобрать клиент и библиотеку.

Необязательное `source_entry avm1_frame` после профиля AS2 поручает backend
установить `@main` как `onEnterFrame` корневого клипа без параметров.
Тело использует локальные SSA и собственные цели переходов. Dis и табличный
исполнитель отклоняют такую точку входа. C API: `FirModule.avm1_frame`.
`source_entry avm1_method @name @first @second` устанавливает именованный
метод корня. За именем идут до восьми разных ASCII-параметров в порядке
вызова. `return %value` возвращает значение вызывающей стороне AVM1.
Инициализатор использует `return` без операнда. Имя и параметры хранятся
с префиксом `@` в `FirModule.avm1_method` и `avm1_parameters`.

`source_entry avm1_asinc @name` задаёт отделённый метод.
`source_captures @a @b` перечисляет свободные лексические имена.
`source_worker @name` содержит одну или несколько строк с экранированным FIR
вложенного тела. Компилятор проверяет и выдаёт его на месте `as.worker`,
`as.block` или `as.function`. `as.local_set` объявляет ячейку активации.
[Исполнение задач](../../../flashVM/doc/ASINC_TASK.ru.md).

Числовые литералы допускают явный +, формы .5/2. для f64 и 0x/0X. Диапазон i32
по-прежнему signed: +0x7fffffff и -0x80000000 допустимы, 0x80000000 — нет.
Десятичные ведущие нули не означают octal. f64.div — IEEE binary64, без свёртки
в компиляторе; ±0, Infinity, NaN не заменяются целочисленными правилами.
[Пример](../examples/profiles/main.fir). FIR-компилятор не создаёт SWF: эта цель выдаёт SWO1; отдельная [Dis-цель](DIS_BACKEND.ru.md) поддерживает ограниченный профиль захвата i32/bool/f64,
а Divide принимается линкером SWL >=0.3.2. Заголовок первой строки — FIR 1.0.

[Новый структурный parser](../frontend/README.ru.md) распознаёт расширенную структуру отдельно; ограничения исполняемого профиля выше сохраняются.

Через C API живые инструкции каждого блока должны быть непрерывны; первый
живой блок — entry, определяемый тегом блока у instructions[0], даже если первый
элемент tombstone. Нарушение layout отвергается до обоих emitter.

## Limbo real provenance / Происхождение Limbo real

`source_language limbo` now pairs with either `source_semantics limbo_i32` or
`source_semantics limbo_real`. The latter records homogeneous source real
lowering, with explicit f64 operations. AS profiles still require avm1_numeric;
forged language/semantics pairs are rejected by the verifier. FIR remains 1.0;
this new optional profile needs an updated reader. Existing profiles and opcode
spellings are unchanged. FirSemantics appends FIR_LIMBO_REAL; existing enum values
are preserved. This metadata records provenance, not a replacement for IR type
checking or an implicit conversion instruction.

Новый профиль сохраняет происхождение real-функции; старые i32/AS-профили и
их числовые значения enum сохранены. Для нового варианта нужен новый reader.

[Dynamic any: implemented status and proposed ADT boundary / Состояние any и проект ADT](DYNAMIC_VALUES.md).

[Compiler 0.26: Unicode strings / Строковые операции](UNICODE_STRINGS.ru.md).

[Dynamic AS globals and property stores](AS_PROPERTIES.md) / [Русский](AS_PROPERTIES.ru.md): typed FIR operations, conservative effects, AVM1 target lowering and explicit Dis rejection.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_extensions_install` | function | [include/flashvm/extensions.h:19](../../../flashVM/include/flashvm/extensions.h#L19) |
<!-- source-links:end -->
