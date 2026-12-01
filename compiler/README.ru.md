# Проекты компиляторов на C99

Версия 0.6.0. [English](README.md).

| Проект | Реализованный компонент |
| --- | --- |
| [AS1](as1/README.ru.md) | [Синтаксический фронтенд](as1/frontend/README.ru.md) и [профиль AVM1 View](as1/view/README.ru.md) |
| [AS2](as2/README.ru.md) | [Синтаксический фронтенд](as2/frontend/README.ru.md) и [профиль отображения с выпуском FIR](as2/view/README.ru.md) |
| [AS3](as3/README.ru.md) | [Синтаксический фронтенд](as3/frontend/README.ru.md) |
| [Limbo](limbo/README.ru.md) | [Синтаксический фронтенд](limbo/frontend/README.ru.md) |

Каждый синтаксический фронтенд отдельно конфигурируется CMake. Необязательный
CMakeLists.txt этой папки собирает все языковые проекты с теми же параметрами
Coco/R. Компиляторы используют C99. Исполняемые профили AS1 и AS2 используют
общий генератор AVM1 и свои синтаксические фронтенды. Отдельная копия AS1
выбирает генератор через `AS1_AVM1_VIEW_ROOT`. Отдельный числовой адаптер
[fir1_source](../fir/v1/doc/SOURCE_SYNTAX.ru.md) действительно выдаёт FIR,
fir1 компилирует его в SWO, а [SWL](../linker/README.ru.md) линкует SWF.

При отделении сохранять общую корневую MIT LICENSE и уведомления авторов
генерируемого кода. Общая сборка рабочего пространства и история Git необязательны.

[Подмножество синтаксиса AS3](as3/README.ru.md), независимый C99/Coco-R; без backend ABC.

[Путь от исходника до SWF и справка](../fir/v1/doc/PIPELINE.ru.md).

[Новая серия синтаксиса, примеры и API](SYNTAX.ru.md).

[Стиль ATG и проверка оформления](../tools/README.ru.md).

Исходники C99 оформлены с отступом 4 пробела, раскрытыми блоками и явными
секциями обработки ошибок. Локальная [.clang-format](.clang-format) сохраняется
при отделении проекта. Генерируемый Coco/R и внешние библиотеки не форматируются.

[Общий каталог примеров](examples.ru.md).

[Сборка для своей и другой ОС/CPU](../BUILDING.ru.md).

[Все пять C API в одном процессе](PARSER_COVERAGE.ru.md).

[0.6.0: Unicode, regexp, CONFIG, Vector, generator boundary](LEXICAL_PROFILE.ru.md).

[Профиль отображения AS2 → FIR → SWO → SWF](as2/view/README.ru.md): общий фронтенд, библиотека и CLI для первого исполняемого AS-представления IDE.

[Знаковые SWF div/mod и удаление неиспользуемой безопасной арифметики](../fir/v1/doc/SWF_INT_DIVMOD.ru.md).

[Paired integer rules / парные целочисленные правила](../fir/v1/doc/INTEGER_PAIRS.md), [RU](../fir/v1/doc/INTEGER_PAIRS.ru.md).

[Известные биты int32 и динамическая арифметика SWF](../fir/v1/doc/INTEGER_FACTS.ru.md): общий C99-анализ, сохранение ошибок и пример.

[Биты после сдвигов и big DCE / Shift facts and big DCE](../fir/v1/doc/SHIFT_FACTS.ru.md).

[Known bit and arithmetic results / Известные битовые и арифметические результаты](../fir/v1/doc/KNOWN_RESULTS.ru.md).
