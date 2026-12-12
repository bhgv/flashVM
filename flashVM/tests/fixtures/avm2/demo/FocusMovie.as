/* Copyright (c) 2026 bhgv
 * EN: Observe a mouse focus veto and focus redirection from a listener.
 * RU: Проверить отмену и перенаправление фокуса мыши из обработчика.
 */
package demo
{
    import flash.display.Sprite;
    import flash.events.FocusEvent;
    import flash.events.MouseEvent;

    public class FocusMovie extends Sprite
    {
        private var other:Sprite;
        private var requests:int;


        /* EN: Create three focus targets and observe Stage input.
         * RU: Создать три цели фокуса и подписаться на ввод Stage. */
        public function FocusMovie()
        {
            var first:Sprite = button("first", 8);
            other = button("other", 100);
            button("second", 53);
            stage.focus = first;
            stage.addEventListener(FocusEvent.MOUSE_FOCUS_CHANGE, change);
            stage.addEventListener(FocusEvent.FOCUS_OUT, changed);
            stage.addEventListener(FocusEvent.FOCUS_IN, changed);
            stage.addEventListener(MouseEvent.MOUSE_DOWN, press);
        }


        /* EN: Place a focusable sprite with the given name and horizontal position.
         * RU: Разместить спрайт с фокусом по заданному имени и координате X. */
        private function button(label:String, x:Number):Sprite
        {
            var item:Sprite = new Sprite();
            item.name = label;
            item.tabEnabled = true;
            item.x = x;
            item.y = 8;
            item.graphics.beginFill(0x606868);
            item.graphics.drawRect(0, 0, 33, 24);
            item.graphics.endFill();
            addChild(item);
            return item;
        }


        /* EN: Return a stable test label for a focus endpoint, including Stage and null.
         * RU: Вернуть тестовое имя получателя фокуса, включая Stage и null. */
        private function label(value:Object):String
        {
            return value === stage ? "stage" : value ? value.name : "-";
        }


        /* EN: Verify the pending change, veto the first and redirect the fifth.
         * RU: Проверить переход, отменить первый и перенаправить пятый. */
        private function change(event:FocusEvent):void
        {
            trace("change|" + label(event.target) + "|" + label(event.relatedObject) + "|" + event.cancelable +
                "|" + (event.keyCode == 0 && !event.shiftKey) + "|" + (event.currentTarget === stage));
            ++requests;
            if (requests == 1)
            {
                event.preventDefault();
            }
            if (requests == 5)
            {
                stage.focus = other;
            }
        }


        /* EN: Record the applied focus transition and its endpoints.
         * RU: Записать выполненную смену фокуса и её получателей. */
        private function changed(event:FocusEvent):void
        {
            trace(event.type + "|" + label(event.target) + "|" + label(event.relatedObject));
        }


        /* EN: Check which object has focus when the Stage sees the press.
         * RU: Проверить получателя фокуса в момент доставки нажатия Stage. */
        private function press(event:MouseEvent):void
        {
            trace("press|" + label(event.target) + "|" + label(stage.focus));
        }
    }
}
