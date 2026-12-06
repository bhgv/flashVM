# TextField.restrict

[Русский](../ru/TextField.restrict.md)

Filter characters in committed keyboard text for an input field. The default is unrestricted.

## Syntax

```actionscript
field.restrict:String
```

## Result and errors

A pattern lists permitted characters or ranges such as `0-9`. `^` switches between inclusion and exclusion; backslash escapes pattern characters. Empty string admits nothing. Assign null to remove an existing restriction. Programmatic edits remain available.

## Availability

Classic Flash Player 6+ · FlashVM AVM1 through SWF 8 · Standalone and DisVM-paired FlashVM with the text library.

## Example

Create a field in a movie with a registered default font. Output shows `0-9`.

```actionscript
var field = _root.createTextField("caption", 12, 8, 8, 90, 24);
field.type = "input";
field.restrict = "0-9";
trace(field.restrict);
```

[TextField](TextField.md) · [TextField.maxChars](TextField.maxChars.md) · [TextField.type](TextField.type.md) · [TextField.text](TextField.text.md) · [Provider guide](../../../flashVM/doc/SWF_AUTHORED_TEXT.md) · [Implementation](../../../flashVM/src/standard/text_input_policy.cpp#L29) · [Official reference](https://open-flash.github.io/mirrors/as2-language-reference/TextField.html#restrict)
