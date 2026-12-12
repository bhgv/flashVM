/* Copyright (c) 2026 bhgv
 * EN: Drive typed clicks on a disabled MovieClip and an ordinary sibling.
 * RU: Проверить щелчки у отключённого MovieClip и его обычного соседа.
 */
package demo
{
    import flash.display.MovieClip;
    import flash.display.Sprite;
    import flash.events.MouseEvent;

    public class DoubleClickMovie extends Sprite
    {
        /* EN: Make both targets and observe bubbling at Stage.
         * RU: Создать две цели и наблюдать всплытие на Stage. */
        public function DoubleClickMovie()
        {
            var left:MovieClip = child("left", 4);
            var right:Sprite = child("right", 70);
            trace("default|" + !left.doubleClickEnabled + "|" + !right.doubleClickEnabled + "|" +
                !stage.doubleClickEnabled);
            left.doubleClickEnabled = true;
            left.enabled = false;
            stage.addEventListener(MouseEvent.DOUBLE_CLICK, bubble);
        }


        /* EN: Paint one target at x, with independent press, release and click listeners.
         * RU: Нарисовать цель в x с отдельными обработчиками нажатия, отпускания и щелчка. */
        private function child(label:String, x:Number):MovieClip
        {
            var sprite:MovieClip = new MovieClip();
            sprite.name = label;
            sprite.x = x;
            sprite.graphics.beginFill(0x224466);
            sprite.graphics.drawRect(0, 0, 36, 36);
            sprite.graphics.endFill();
            sprite.addEventListener(MouseEvent.MOUSE_DOWN, record);
            sprite.addEventListener(MouseEvent.MOUSE_UP, record);
            sprite.addEventListener(MouseEvent.CLICK, record);
            sprite.addEventListener(MouseEvent.DOUBLE_CLICK, record);
            addChild(sprite);
            return sprite;
        }


        /* EN: Record target identity and the order on the selected sprite.
         * RU: Записать совпадение цели и порядок событий на выбранном клипе. */
        private function record(event:MouseEvent):void
        {
            trace(event.currentTarget.name + "|" + event.type + "|" + (event.currentTarget === event.target));
        }


        /* EN: Verify that the paired click bubbles as a released, noncancelable event.
         * RU: Проверить всплытие двойного щелчка без нажатой кнопки и возможности отмены. */
        private function bubble(event:MouseEvent):void
        {
            trace("bubble|" + event.target.name + "|" +
                (event.currentTarget === stage && event.eventPhase == 3 && event.bubbles &&
                 !event.cancelable && !event.buttonDown));
            var clone:Function = event.clone;
            var copy:MouseEvent = clone() as MouseEvent;
            trace("clone|" + (copy !== event && copy.target === null && copy.currentTarget === null &&
                copy.eventPhase == 2 && copy.type === event.type && copy.localX === event.localX &&
                copy.localY === event.localY && event.stageX !== event.localX && copy.stageX === copy.localX &&
                copy.bubbles && !copy.cancelable && !copy.buttonDown));
        }
    }
}
