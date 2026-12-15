// Copyright (c) 2026 bhgv
// EN: Check programmatic TextField selection, UTF-16 indices and focus retention.
// RU: Проверить программное выделение TextField, индексы UTF-16 и сохранение при смене фокуса.
package demo
{
    import flash.display.Sprite;
    import flash.text.TextField;
    import flash.text.TextFieldType;

    public final class TextSelectionMovie extends Sprite
    {
        // EN: Exercise a focus change and a bound setSelection method on separate fields.
        // RU: Сменить фокус и вызвать связанный метод setSelection для независимых полей.
        public function TextSelectionMovie()
        {
            var first:TextField = new TextField();
            first.type = TextFieldType.INPUT;
            first.text = "A" + String.fromCharCode(0xd83d, 0xde00) + "BC";
            addChild(first);
            var second:TextField = new TextField();
            second.type = TextFieldType.INPUT;
            second.text = "second";
            second.x = 120;
            addChild(second);
            snapshot(first);
            var select:Function = first.setSelection;
            select(4, 1);
            snapshot(first);
            stage.focus = first;
            snapshot(first);
            stage.focus = second;
            second.setSelection(2, 2);
            snapshot(second);
            snapshot(first);
            select(3, 3);
            snapshot(first);
            stage.focus = first;
            select(99, 99);
            snapshot(first);
            try
            {
                select(1);
            }
            catch (error:ArgumentError)
            {
                trace(error.errorID);
            }
            snapshot(first);
            select(4, 1);
            stage.focus = second;
            var replace:Function = first.replaceSelectedText;
            replace("<>");
            trace(first.text);
            snapshot(first);
            first.replaceSelectedText("!");
            trace(first.text);
            snapshot(first);
            stage.focus = first;
            first.setSelection(1, 4);
            first.replaceSelectedText("");
            trace(first.text);
            snapshot(first);
            trace("preserve", first.alwaysShowSelection);
            stage.focus = second;
            first.alwaysShowSelection = true;
            first.setSelection(0, 2);
            trace("preserve", first.alwaysShowSelection, stage.focus === second);
        }


        // EN: Trace the UTF-16 length, normalized range and moving endpoint.
        // RU: Вывести длину UTF-16, упорядоченный диапазон и подвижную границу.
        private function snapshot(field:TextField):void
        {
            trace(field.length, field.selectionBeginIndex, field.selectionEndIndex, field.caretIndex);
        }
    }
}
