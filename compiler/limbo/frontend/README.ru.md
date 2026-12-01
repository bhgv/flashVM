# Синтаксический фронтенд LIMBO

Версия 0.10.0. [English](README.md).

Читаемый файл [limbo.atg](limbo.atg) — исходник сканера и парсера.
Грамматику дополняют [объявления](declarations.atg), [операторы](statements.atg),
[выражения](expressions.atg) и [ссылки на типы](types.atg).
Используется C-бэкенд [bhgv/coco-r-C](https://github.com/bhgv/coco-r-C).
Встроенные предикаты, драйвер и генерируемый код собираются как C99 без расширений.
Синтаксический разбор дополнен каталогом и сигнатурами с первой проверкой имён
параметров. Полные типизированный AST, проверка типов, Dis-бэкенд и запись SWF
пока не реализованы.

## Сборка и отделение

Нужны уже собранный внешний C-генератор и соответствующая ему папка `frames/`.
Корневая сборка собирает выбранные исходники генератора из tools/coco-r-C;
отделённый проект по-прежнему принимает явные пути к генератору и frames.
Команды из этой папки фронтенда:

```sh
cmake -S . -B build \
  -DCOCOR_ROOT=/absolute/path/to/coco-r-C \
  -DCOCOR_EXECUTABLE=/absolute/path/to/coco-r-C/cocor
cmake --build build
ctest --test-dir build --output-on-failure
./build/limbo_parse /path/to/source
```

Готовой программе генератор не нужен. Python 3 используется только тестами;
для сборки без него задайте `-DBUILD_TESTING=OFF`. Нужны CMake 3.16+ и C99-компилятор.
При многоконфигурационной сборке Windows программа находится в папке выбранной
конфигурации, например `build/Debug`; запуск на Windows здесь не проверялся.
Необязательная сборка всех фронтендов: [../../CMakeLists.txt](../../CMakeLists.txt).
Те же параметры работают при сборке из родительского проекта языка.

Папку можно копировать и переименовывать: сборка не требует FlashVM, линковщика,
соседних фронтендов и файлов общего корня. В отдельном дистрибутиве сохранить
общую корневую MIT LICENSE и уведомления авторов шаблонов в генерируемых файлах.
C-код и заголовки создаются только в `build/generated/` и не коммитятся.
У каждого фронтенда есть программа и C-библиотека с префиксами символов.
Повторные вызовы сбрасывают состояние; вызовы одного парсера сериализуются.
C API описан в README проекта языка.

## Драйвер и диагностика

[main.c](main.c) открывает один файл, проверяет UTF-8 и перематывает тот же
дескриптор перед разбором. Отклоняются некорректные, усечённые и избыточные
последовательности, суррогаты, значения выше U+10FFFF и встроенный NUL.
Начальный UTF-8 BOM поддерживается выбранным генератором. Нужен файл с возможностью
позиционирования. Позиции и столбцы считаются **в байтах**. Категории Unicode в
именах и семантика escape-последовательностей пока отдельно не проверяются.
Строки сохраняют исходные байты.

Публичный интерфейс — [frontend.h](frontend.h), [api.c](api.c).

`limbo_check(bytes, size, diagnostic)` / `limbo_read(FILE*, diagnostic)`
возвращают 1 при принятии, 0 при отказе; diagnostic может быть NULL.
Память и потоки принадлежат вызывающему. Вызовы одного парсера сериализовать;
после отказа разрешён новый вызов. Принимается не более 2 MiB UTF-8.
Коды -3/-4 обозначают ограничения глубины/работы; это не ошибка языка.
При ресурсном отказе координаты могут быть нулевыми. Проверка синтаксиса
не заменяет анализ типов, символов и допустимости return/break.

## Покрытие и границы синтаксиса

Распознаются implement и интерфейсные единицы, include, module, ADT и варианты
pick, определения функций, группы параметров, базовые/составные типы, константы,
импорты, кортежи, массивы/срезы, создание/отправка/приём каналов, spawn, case/alt/pick,
циклы, вызовы и уровни приоритетов выражений. AheadArrow останавливает тело ветви
перед следующим внешним условием без потребления входа; учитывает кавычки,
комментарии и вложенность круглых/квадратных скобок. Пустые тела ветвей допустимы.

Это начальный профиль классического языка, а не полный компилятор Inferno.
Полиморфные/exception-конструкции добавлены в 0.4.2; проверки типов/контекста
пока отсутствуют. Предпросмотр условий не заменяет семантическое разрешение:
сложным условиям с фигурными скобками требуется доработка. include распознаётся,
но файлы не открываются и не разворачиваются. Проверки числовых диапазонов,
оснований и категорий Unicode в именах относятся к дальнейшим проходам.

## Проверки

[tests/check.py](tests/check.py): генерация/сборка на Linux, корректный и ошибочный
синтаксис, UTF-8/BOM, повреждённые кодировки, NUL и отсутствующий входной файл.
Время каждого процесса ограничено. Проверена также сборка и тесты отдельно
скопированной и переименованной папки фронтенда с `-pedantic-errors`.

## Указатель правил грамматики

[Limbo](declarations.atg#L7) | [Top](declarations.atg#L14) | [NamedTop](declarations.atg#L42) | [DeclarationTail](declarations.atg#L54) | [DeclType](declarations.atg#L77) | [AdtMember](declarations.atg#L96) | [Tags](declarations.atg#L136) | [Names](declarations.atg#L149) | [Name](declarations.atg#L152) | [Type](declarations.atg#L103) | [Parameters](statements.atg#L7) | [Formal](statements.atg#L14) | [FunctionTail](statements.atg#L50) | [Block](statements.atg#L64) | [Statement](statements.atg#L69) | [IfStatement](statements.atg#L151) | [WhileStatement](statements.atg#L140) | [ForStatement](statements.atg#L183) | [CaseStatement](statements.atg#L206) | [AltStatement](statements.atg#L220) | [CaseArm](statements.atg#L95) | [PickStatement](statements.atg#L250) | [PickArm](statements.atg#L255) | [ArmBody](statements.atg#L241) | [Qualifiers](statements.atg#L297) | [Expression](expressions.atg#L7) | [Assignment](expressions.atg#L10) | [Cons](expressions.atg#L58) | [LogicalOr](expressions.atg#L73) | [LogicalAnd](expressions.atg#L76) | [BitOr](expressions.atg#L62) | [BitXor](expressions.atg#L102) | [BitAnd](expressions.atg#L115) | [Equality](expressions.atg#L128) | [Relational](expressions.atg#L141) | [Shift](expressions.atg#L158) | [Additive](expressions.atg#L177) | [Product](expressions.atg#L194) | [Unary](expressions.atg#L211) | [Initializer](expressions.atg#L312) | [Postfix](expressions.atg#L340) | [Primary](expressions.atg#L343)

## Описание языка

[Limbo language reference, syntax summary](https://www.inferno-os.org/inferno/papers/limbo.html).

Добавлены метки while/do/for/case/alt/pick, list of, унарный *,
проверяемая форма array и срезы с необязательными границами. См. [обзор](../README.ru.md).

## Синтаксис 0.4.2

Добавлены implement со списком модулей, полиморфные функции/ADT/типы и for-ограничения,
exception/raises/raise и обработчики блока, fixed-типы/преобразования, **/**=,
array of byte-преобразование, завершающая запятая list и срезы с пропущенными
границами. Последний параметр * проверяется (E1302); пустые case/alt/pick и
пустое for-ограничение отклоняются. Сверка с текущей грамматикой Inferno исправила
старый запрет нижней границы среза: a[:n] и a[:] допустимы.
Include-файлы не раскрываются; cast по именованному/параметризованному типу поддержан. Символы/типы и полная
семантическая неоднозначность type/value в полиморфных аргументах ещё требуют
работы. Это не полный Inferno-компилятор и не генератор Dis.

[Полиморфный пример](../examples/Polymorphic.b), [официальная грамматика](https://github.com/inferno-os/inferno-os/blob/master/limbo/limbo.y).

Новые правила / [PolyParameters](types.atg#L7) | [ForPoly](types.atg#L76) | [Raises](types.atg#L110) | [FixedType](types.atg#L150) | [Export](types.atg#L211)

[Parser coverage 0.6.0](../../PARSER_COVERAGE.ru.md) documents XML/cast fixes and remaining boundaries.

Вспомогательный C-код в авторитетной ATG: [NamedCastAhead](limbo.atg#L158).

[Лексический профиль 0.6.0](../../LEXICAL_PROFILE.ru.md).

0.6.0: [AheadArrow](limbo.atg#L33).

Добавлены [деревья конкретных правил с собственным владением](TREE.ru.md),
C99 API и отдельная утилита `limbo_tree`. Проверен также C-host/C-output путь
[coco-r-limbo](https://github.com/bhgv/coco-r-limbo).

## Проход объявлений интерфейса

Добавлены C99-библиотека `limbo_interfaces` и утилита `limbo_interface` поверх
того же дерева Coco/R. [Контракт, ограничения и ориентиры C backend](INTERFACES.ru.md).
[Проверки](INTERFACE_VALIDATION.md).

[Own compiler priority / Приоритет Limbo](../../../compiler/limbo/OWN_COMPILER.md) ·
[Two-way .m external AS/Dis modules / Внешние модули](../../../compiler/limbo/examples/external-modules/README.md) ·
[Owned tools / Инструменты](../../../tools/UPSTREAMS.md).

[Function signatures / Сигнатуры функций](SIGNATURES.ru.md)

Синтаксис расширения: тип `table of T`, создание `table of T`, операция `keysof`. Распознавание синтаксиса ещё не реализует семантический анализ и lowering в FIR. [Исполняемый модуль и текущие границы](../../../disVM/examples/hybrid-table/README.ru.md).

[Native C interface backend](NATIVE_C.md) / [Русский](NATIVE_C.ru.md).

[Outer alias resolution / Внешние алиасы](ALIASES.md) · [RU](ALIASES.ru.md).

[Generated remote scalar owner](../../../disVM/examples/remote-scalar/README.ru.md) — `limbo_remote_owner`, C99, fn(int):int.
