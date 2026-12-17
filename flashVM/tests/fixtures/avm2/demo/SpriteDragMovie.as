/* Copyright (c) 2026 bhgv
 * EN: Start a bounded Sprite drag and stop it through a bound method on mouse down.
 * RU: Начать перетаскивание Sprite в пределах прямоугольника и остановить по нажатию мыши.
 */
package demo
{
    import flash.display.MovieClip;
    import flash.display.Sprite;
    import flash.events.MouseEvent;
    import flash.geom.Rectangle;

    public class SpriteDragMovie extends MovieClip
    {
        private var item:Sprite;
        private var landing:Sprite;
        private var stopItem:Function;


        // EN: Attach a visible Sprite, retain its drag methods and start a bounded drag.
        // RU: Разместить видимый Sprite, сохранить методы и начать перетаскивание с ограничениями.
        public function SpriteDragMovie()
        {
            landing = new Sprite();
            landing.graphics.beginFill(0x33aa22);
            landing.graphics.drawRect(30, 40, 20, 20);
            landing.graphics.endFill();
            addChild(landing);
            item = new Sprite();
            item.graphics.beginFill(0x115577);
            item.graphics.drawRect(0, 0, 20, 20);
            item.graphics.endFill();
            addChild(item);
            item.addEventListener(MouseEvent.MOUSE_DOWN, stopOnPress);
            var startItem:Function = item.startDrag;
            stopItem = item.stopDrag;
            trace("methods", startItem.length, stopItem.length, item.dropTarget === null);
            startItem(true, new Rectangle(10, 20, 20, 20));
        }


        // EN: End the current drag with the saved closure, using the Sprite's current coordinates.
        // RU: Остановить перетаскивание сохранённой функцией и вывести текущие координаты Sprite.
        private function stopOnPress(event:MouseEvent):void
        {
            trace("over", item.dropTarget === landing);
            stopItem();
            trace("stopped", item.x, item.y, item.dropTarget === landing);
            stage.addEventListener(MouseEvent.MOUSE_MOVE, readLastDrop);
        }


        private function readLastDrop(event:MouseEvent):void
        {
            trace("last drop", item.dropTarget === landing);
        }
    }
}
