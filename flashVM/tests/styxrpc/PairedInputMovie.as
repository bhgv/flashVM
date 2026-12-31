// Copyright (c) 2026 bhgv
// EN: Observe AVM2 DVI1 events through the normal Stage and TextField.
// RU: Наблюдать события DVI1 AVM2 через обычные Stage и TextField.
package
{
    import flash.display.MovieClip;
    import flash.events.Event;
    import flash.events.KeyboardEvent;
    import flash.events.MouseEvent;
    import flash.events.TextEvent;
    import flash.events.TouchEvent;
    import flash.text.TextField;
    import flash.ui.Multitouch;
    import flash.ui.MultitouchInputMode;

    public final class PairedInputMovie extends MovieClip
    {
        private var entry:TextField;
        private var firstKey:Boolean = true;

        // EN: Build a focusable field, register real listeners and announce readiness.
        // RU: Создать поле с фокусом, зарегистрировать слушателей и сообщить готовность.
        public function PairedInputMovie()
        {
            super();
            this.stop();
            var field:* = new TextField();
            this.entry = field;
            var target:* = this.stage;
            field.type = "input";
            field.width = 120;
            field.height = 24;
            field.text = "";
            this.addChild(this.entry);
            target.focus = this.entry;
            target.addEventListener(KeyboardEvent.KEY_DOWN, this.key);
            target.addEventListener(KeyboardEvent.KEY_UP, this.key);
            field.addEventListener(TextEvent.TEXT_INPUT, this.text);
            field.addEventListener(Event.CHANGE, this.change);
            target.addEventListener(MouseEvent.MOUSE_DOWN, this.mouse);
            target.addEventListener(MouseEvent.MOUSE_UP, this.mouse);
            target.addEventListener(MouseEvent.CLICK, this.mouse);
            target.addEventListener(MouseEvent.MOUSE_WHEEL, this.mouse);
            target.addEventListener("middleMouseDown", this.mouse);
            target.addEventListener("middleMouseUp", this.mouse);
            target.addEventListener(Event.CANCEL, this.cancel);
            target.addEventListener(TouchEvent.TOUCH_BEGIN, this.contact);
            target.addEventListener(TouchEvent.TOUCH_MOVE, this.contact);
            target.addEventListener(TouchEvent.TOUCH_END, this.contact);
            target.addEventListener(TouchEvent.TOUCH_TAP, this.contact);
            Multitouch.inputMode = MultitouchInputMode.TOUCH_POINT;
            trace("DVI1-AS3-READY");
        }

        // EN: Report the actual admitted capability and keyboard modifier snapshot.
        // RU: Сообщить фактический допуск касаний и снимок модификаторов клавиатуры.
        private function key(event:KeyboardEvent):void
        {
            if (this.firstKey)
            {
                this.firstKey = false;
                trace("DVI1-AS3-CAP|" + String(Multitouch.maxTouchPoints));
            }
            trace("DVI1-AS3-KEY|" + event.type + "|" + String(event.keyCode) + "|" + String(event.charCode) + "|" + String(event.shiftKey));
        }

        // EN: Cancel one committed packet to exercise the editor's normal policy.
        // RU: Отменить один подтверждённый пакет штатной политикой редактора.
        private function text(event:TextEvent):void
        {
            trace("DVI1-AS3-TEXT|" + event.text);
            if (event.text == "skip")
            {
                event.preventDefault();
            }
        }

        // EN: Report the text actually inserted by the editor.
        // RU: Сообщить текст, действительно вставленный редактором.
        private function change(event:Event):void
        {
            var field:* = this.entry;
            trace("DVI1-AS3-CHANGE|" + field.text);
        }

        // EN: Report pointer transitions; a real click after reset is distinguishable.
        // RU: Сообщить переходы мыши; настоящий щелчок после сброса отличим.
        private function mouse(event:MouseEvent):void
        {
            trace("DVI1-AS3-MOUSE|" + event.type + "|" + String(event.stageX) + "|" + String(event.stageY) + "|" + String(event.buttonDown) + "|" + String(event.delta));
        }

        // EN: Observe a lost pointer without fabricating a click or up.
        // RU: Наблюдать отзыв указателя без ложного щелчка/отпускания.
        private function cancel(event:Event):void
        {
            trace("DVI1-AS3-CANCEL");
        }

        // EN: Change the requested policy mid-contact; existing IDs retain their route.
        // RU: Изменить политику при активном касании; старые ID сохраняют маршрут.
        private function contact(event:TouchEvent):void
        {
            var field:* = this.entry;
            trace("DVI1-AS3-TOUCH|" + event.type + "|" + String(event.touchPointID) + "|" + String(event.isPrimaryTouchPoint) + "|" + String(event.stageX) + "|" + String(event.stageY) + "|" + String(event.sizeX) + "|" + String(event.sizeY) + "|" + String(event.pressure));
            if (event.type == TouchEvent.TOUCH_MOVE && event.touchPointID == 11)
            {
                Multitouch.inputMode = MultitouchInputMode.NONE;
            }
            if (event.type == TouchEvent.TOUCH_END && event.touchPointID == 11)
            {
                Multitouch.inputMode = MultitouchInputMode.TOUCH_POINT;
            }
            if (event.type == TouchEvent.TOUCH_TAP)
            {
                trace("DVI1-AS3-DONE|" + field.text);
            }
        }
    }
}
