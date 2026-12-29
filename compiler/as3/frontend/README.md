# AS3 frontend

[Русский](README.ru.md) · [Build, coverage and limitations](../README.md).

Grammar: [`grammar/`](grammar/); driver: `main.c`; tests: `tests/check.py`.

## Name binding 0.8.0

The program model records lexical definition sites, imported catalog IDs,
source namespace directives and captures of outer function or task locals.
Unresolved, ambiguous and runtime lookups have explicit result kinds.
[Bind a source file](as3_bind_program.md) · [Free the result](as3_program_free.md)

## Declaration tree 0.6.0

[Collect declaration spans and parents](as3_collect_declarations.md) · [Free the result](as3_declarations_free.md).

## Syntax tree 0.7.0

The tree contains declarations, statements and expressions with byte ranges.
Operator nodes preserve precedence and associativity, including calls of a
constructor followed by property access, indexing or another call. Name
components, namespace directives, annotations, parameters, catch clauses and
interpolations are available to later compiler stages.
[Collect syntax](as3_collect_syntax.md) · [Free the tree](as3_syntax_free.md)

## Current syntax 0.5.0

Supports ASI/restricted line breaks; declaration/member metadata; nested
Vector.<...>; regexp with g/i/m/s/x and duplicate-flag checks; E4X XML/XMLList,
comments, CDATA, PI, expression-interpolated names/values, attribute/wildcard/
namespace/computed selectors, descendants and filters; default xml namespace.
The contextual word `dynamic` is accepted in binding names and expressions
as well as in declaration modifiers.
XML interpolations use the ordinary Coco/R expression grammar, including nested
XML/regexp. Shift operators remain ordinary operators outside type context.
Static closing names, delimiters, Unicode XML names, reference spelling,
numeric reference ranges, comments and PI are checked. Entity/namespace/type
resolution, DTD and complete regexp-engine compatibility are not implemented. This is not complete XML validation or E4X execution.
Assignment targets and name, type and execution context rules require
semantic analysis after collection.

[XmlVector.as](../examples/XmlVector.as) is a syntax example; see the examples README.

New rules / [Metadata](grammar/declarations.atg#L250) | [TypeClose](grammar/declarations.atg#L267) | [XmlLiteral](grammar/declarations.atg#L349) | [XmlProperty](grammar/declarations.atg#L361) | [XmlSelector](grammar/declarations.atg#L370) | [Terminator](grammar/declarations.atg#L393)

[Parser coverage 0.6.0](../../PARSER_COVERAGE.md) documents XML/cast fixes and remaining boundaries.

Shared E4X lexical goal for Coco/R: [XmlCode](e4x_markup.inc#L42) | [XmlStart](e4x_markup.inc#L70) | [XmlName](e4x_markup.inc#L83) | [XmlChar](e4x_markup.inc#L102) | [XmlReference](e4x_markup.inc#L111) | [XmlComment](e4x_markup.inc#L149) | [XmlUntil](e4x_markup.inc#L170) | [XmlElement](e4x_markup.inc#L195).

[Lexical profile 0.6.0](../../LEXICAL_PROFILE.md).

0.6.0: [Identifier](grammar/declarations.atg#L408) | [IdentifierUnit](grammar/identifiers.atg#L38) | [IdentifierLine](grammar/identifiers.atg#L220) | [as3_identifier_valid](grammar/identifiers.atg#L91) | [as3_identifier_space](grammar/identifiers.atg#L115) | [as3_string_valid](grammar/identifiers.atg#L180) | [RegexPattern](grammar/regexp.atg#L339) | [RegexExpression](grammar/regexp.atg#L299) | [RegexEscape](grammar/regexp.atg#L88) | [RegexQuantifier](grammar/regexp.atg#L209) | [RegexClass](grammar/regexp.atg#L172) | [VectorLiteral](grammar/values.atg#L71) | [ConfigBlock](grammar/statements.atg#L45) | [ConfigMembers](grammar/statements.atg#L57).

## AS3 nullish coalescing and conditional member reads

The project compiler emits lazy branches for `??` and public `?.` reads and calls, preserving false, zero and empty strings.

[Syntax and precedence](grammar/expressions.atg) · [Lookahead](grammar/lookahead.atg) · [UTF-8 spans](tests/syntax_tree.c). This frontend records the tree. The FIR project compiler implements execution separately.
