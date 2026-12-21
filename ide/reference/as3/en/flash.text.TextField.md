# flash.text.TextField

[Русский](../ru/flash.text.TextField.md)

A display object for Unicode text. Set `type` to `"input"` when the user should be able to edit it. Assigning `text` replaces its contents. Set `defaultTextFormat` before assigning text, or use [setTextFormat](flash.text.TextField.setTextFormat.md) to format an existing range.

![Text field, paragraph and glyph formatting](../../images/text-format.svg)

## Example

```actionscript
import flash.text.TextField;

var label:TextField = new TextField();
label.width = 240;
label.text = "Ready";
addChild(label);
```

See [TextFormat](flash.text.TextFormat.md) for character and paragraph attributes and [TextField.text](flash.text.TextField.text.md) for the text property.
