// Copyright (c) 2026 bhgv
// EN: Observe a system reading, a cancelable candidate and the published text edit.
// RU: Наблюдать строку чтения, отменяемый выбор и опубликованную правку текста.
package demo
{
    import flash.display.Sprite;
    import flash.events.Event;
    import flash.events.IMEEvent;
    import flash.events.TextEvent;
    import flash.system.System;
    import flash.text.TextField;
    import flash.text.TextFieldType;

    public final class TextCompositionMovie extends Sprite
    {
        private var first:TextField;
        private var second:TextField;


        // EN: Focus a selection that spans both UTF-16 units of a supplementary scalar.
        // RU: Выделить обе единицы UTF-16 дополнительного символа в поле с фокусом.
        public function TextCompositionMovie()
        {
            first = editor("first", "A\uD83D\uDE42B");
            second = editor("second", "Z");
            stage.focus = first;
            first.setSelection(1, 3);
            second.setSelection(1, 1);
            System.ime.addEventListener(IMEEvent.IME_COMPOSITION, reading);
            addEventListener(TextEvent.TEXT_INPUT, candidate);
            addEventListener(Event.CHANGE, changed);
        }


        // EN: Attach an editable target with a traceable name.
        // RU: Добавить редактируемое поле, имя которого видно в трассе.
        private function editor(name:String, text:String):TextField
        {
            var field:TextField = new TextField();
            field.name = name;
            field.type = TextFieldType.INPUT;
            field.multiline = true;
            field.text = text;
            addChild(field);
            return field;
        }


        // EN: Verify the IME dispatcher and force a reentrant focus transition.
        // RU: Проверить диспетчер IME и сменить фокус из обработчика события.
        private function reading(event:IMEEvent):void
        {
            trace("reading", event.text, event.target === System.ime, event.cancelable);
            if (event.text == "move")
            {
                stage.focus = second;
            }
        }


        // EN: Read the committed text before insertion and reject one candidate.
        // RU: Считать текст до вставки и отклонить один вариант.
        private function candidate(event:TextEvent):void
        {
            var field:TextField = event.target as TextField;
            trace("candidate", field.name, event.text, event.bubbles, event.cancelable, field.text);
            if (event.text == "reject")
            {
                event.preventDefault();
            }
        }


        // EN: Read the UTF-16 caret after the default edit.
        // RU: Считать позицию курсора UTF-16 после обычной правки.
        private function changed(event:Event):void
        {
            var field:TextField = event.target as TextField;
            trace("edit", field.name, field.text, field.caretIndex);
        }
    }
}
