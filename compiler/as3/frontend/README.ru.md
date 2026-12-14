# Фронтенд AS3

[Сборка, покрытие и ограничения](../README.ru.md).

Грамматика: [`grammar/`](grammar/); драйвер: `main.c`; тесты: `tests/check.py`.

## Дерево деклараций 0.6.0

[Получить диапазоны и связи деклараций](as3_collect_declarations.ru.md) · [Освободить результат](as3_declarations_free.ru.md).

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
Это не полная валидация XML и не выполнение E4X. AST и проверки контекста/левой части ещё нужны для полного фронтенда.

[XmlVector.as](../examples/XmlVector.as) — пример синтаксиса; см. README примеров.

Новые правила / [Metadata](grammar/declarations.atg#L310) | [TypeClose](grammar/declarations.atg#L326) | [XmlLiteral](grammar/declarations.atg#L407) | [XmlProperty](grammar/declarations.atg#L413) | [XmlSelector](grammar/declarations.atg#L421) | [Terminator](grammar/declarations.atg#L439)

[Parser coverage 0.6.0](../../PARSER_COVERAGE.ru.md) documents XML/cast fixes and remaining boundaries.

Общий режим чтения E4X для Coco/R: [XmlCode](e4x_markup.inc#L42) | [XmlStart](e4x_markup.inc#L70) | [XmlName](e4x_markup.inc#L83) | [XmlChar](e4x_markup.inc#L102) | [XmlReference](e4x_markup.inc#L111) | [XmlComment](e4x_markup.inc#L149) | [XmlUntil](e4x_markup.inc#L170) | [XmlElement](e4x_markup.inc#L195).

[Лексический профиль 0.6.0](../../LEXICAL_PROFILE.ru.md).

0.6.0: [Identifier](grammar/declarations.atg#L454) | [IdentifierUnit](grammar/identifiers.atg#L38) | [IdentifierLine](grammar/identifiers.atg#L220) | [as3_identifier_valid](grammar/identifiers.atg#L91) | [as3_identifier_space](grammar/identifiers.atg#L115) | [as3_string_valid](grammar/identifiers.atg#L180) | [RegexPattern](grammar/regexp.atg#L339) | [RegexExpression](grammar/regexp.atg#L299) | [RegexEscape](grammar/regexp.atg#L88) | [RegexQuantifier](grammar/regexp.atg#L209) | [RegexClass](grammar/regexp.atg#L172) | [VectorLiteral](grammar/declarations.atg#L47) | [ConfigBlock](grammar/statements.atg#L45) | [ConfigMembers](grammar/statements.atg#L51).
