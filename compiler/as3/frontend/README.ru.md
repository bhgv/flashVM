# Фронтенд AS3

[English](README.md) · [Сборка, покрытие и ограничения](../README.ru.md).

Грамматика: [`grammar/`](grammar/); драйвер: `main.c`; тесты: `tests/check.py`.

## Привязка имён 0.8.0

Модель программы хранит лексические определения, идентификаторы импорта
из каталога, директивы пространств исходника и захваты локальных переменных
окружающей функции или задачи. Для отсутствующей, неоднозначной и динамической
привязки предусмотрены отдельные виды результата.
[Связать имена исходника](as3_bind_program.ru.md) · [Освободить результат](as3_program_free.ru.md)

## Дерево деклараций 0.6.0

[Получить диапазоны и связи деклараций](as3_collect_declarations.ru.md) · [Освободить результат](as3_declarations_free.ru.md).

## Дерево синтаксиса 0.7.0

Дерево содержит декларации, операторы и выражения с байтовыми диапазонами.
Узлы операций сохраняют приоритеты и ассоциативность, в том числе при
обращении к свойству, индексации или вызове после вызова конструктора.
Следующим этапам компиляции доступны компоненты имён, директивы пространств
имён, аннотации, параметры, обработчики исключений и подстановки.
[Собрать дерево синтаксиса](as3_collect_syntax.ru.md) · [Освободить дерево](as3_syntax_free.ru.md)

## Текущий синтаксис 0.5.0

Поддержаны ASI и ограниченные переводом строки конструкции; metadata перед
декларациями/членами; вложенные `Vector.<…>`; regexp с g/i/m/s/x и проверкой
повторов флагов; E4X XML/XMLList, комментарии, CDATA, PI, имена/значения через
`{выражение}`, атрибуты, wildcard/namespace/вычисляемые селекторы, потомки и
фильтры; `default xml namespace`. Слово `dynamic` допустимо в именах и
выражениях, а перед объявлением используется как модификатор. Выражения внутри XML разбираются обычной
Coco/R-грамматикой, включая вложенные XML/regexp. Сдвиги остаются обычными
операторами вне типов. Проверяются статические закрывающие имена XML, Unicode-имена, разделители,
форма entity-ссылок, диапазоны числовых ссылок, комментарии и PI. Разрешение
сущностей/пространств имён/типов, DTD и полная совместимость regexp-движка не реализованы.
Цели присваиваний и правила имён, типов и контекста выполнения проверяются
семантическим анализом после сбора.

[XmlVector.as](../examples/XmlVector.as) — пример синтаксиса; см. README примеров.

Новые правила / [Metadata](grammar/declarations.atg#L250) | [TypeClose](grammar/declarations.atg#L267) | [XmlLiteral](grammar/declarations.atg#L349) | [XmlProperty](grammar/declarations.atg#L361) | [XmlSelector](grammar/declarations.atg#L370) | [Terminator](grammar/declarations.atg#L393)

[Покрытие парсера 0.6.0](../../PARSER_COVERAGE.ru.md) описывает исправления XML и приведений и ограничения.

Общий режим чтения E4X для Coco/R: [XmlCode](e4x_markup.inc#L42) | [XmlStart](e4x_markup.inc#L70) | [XmlName](e4x_markup.inc#L83) | [XmlChar](e4x_markup.inc#L102) | [XmlReference](e4x_markup.inc#L111) | [XmlComment](e4x_markup.inc#L149) | [XmlUntil](e4x_markup.inc#L170) | [XmlElement](e4x_markup.inc#L195).

[Лексический профиль 0.6.0](../../LEXICAL_PROFILE.ru.md).

0.6.0: [Identifier](grammar/declarations.atg#L408) | [IdentifierUnit](grammar/identifiers.atg#L38) | [IdentifierLine](grammar/identifiers.atg#L220) | [as3_identifier_valid](grammar/identifiers.atg#L91) | [as3_identifier_space](grammar/identifiers.atg#L115) | [as3_string_valid](grammar/identifiers.atg#L180) | [RegexPattern](grammar/regexp.atg#L339) | [RegexExpression](grammar/regexp.atg#L299) | [RegexEscape](grammar/regexp.atg#L88) | [RegexQuantifier](grammar/regexp.atg#L209) | [RegexClass](grammar/regexp.atg#L172) | [VectorLiteral](grammar/values.atg#L71) | [ConfigBlock](grammar/statements.atg#L45) | [ConfigMembers](grammar/statements.atg#L57).

## Подстановка и условное чтение членов AS3

Компилятор проектов выпускает условные переходы для `??` и открытых чтений и вызовов через `?.` с сохранением false, нуля и пустой строки.

[Синтаксис и приоритеты](grammar/expressions.atg) · [Предпросмотр](grammar/lookahead.atg) · [Диапазоны UTF-8](tests/syntax_tree.c). Этот фронтенд записывает дерево. Исполнение реализовано отдельно в компиляторе проектов FIR.
