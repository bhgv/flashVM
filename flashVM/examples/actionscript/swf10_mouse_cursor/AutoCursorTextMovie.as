// Copyright (c) 2026 bhgv
// EN: Three independent text regions for AUTO selection with a registered test font.
// RU: Три независимых текстовых поля для проверки AUTO с тестовым шрифтом.
package
{
    import flash.display.MovieClip;
    import flash.text.TextField;
    import flash.text.TextFieldType;
    import flash.ui.Mouse;
    import flash.ui.MouseCursor;

    public final class AutoCursorTextMovie extends MovieClip
    {
        // EN: Create selectable, nonselectable and editable fields in stage pixels.
        // RU: Создать выделяемое, невыделяемое и редактируемое поля в пикселях сцены.
        public function AutoCursorTextMovie()
        {
            super();
            stop(); // Only host input matters / Значим только ввод хоста.
            Mouse.cursor = MouseCursor.AUTO;
            addChild(fieldAt(20, true, TextFieldType.DYNAMIC));
            addChild(fieldAt(90, false, TextFieldType.DYNAMIC));
            addChild(fieldAt(160, true, TextFieldType.INPUT));
            trace("text", Mouse.cursor, stage != null);
        }

        // EN: Create a display field whose viewport, not a particular glyph, is selectable.
        // RU: Создать поле, у которого выделяется viewport, а не только контур буквы.
        private function fieldAt(left:Number, selectable:Boolean, kind:String):TextField
        {
            var field:TextField = new TextField();
            field.x = left;
            field.y = 20;
            field.width = 55;
            field.height = 30;
            field.selectable = selectable;
            field.type = kind;
            field.text = "A"; // Original generated test face contains this glyph / Тестовый глиф.
            return field;
        }
    }
}
