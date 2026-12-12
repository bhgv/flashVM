// Copyright (c) 2026 bhgv
// EN: Drive display geometry and real pointer delivery with linked E4X data.
// RU: Задать геометрию сцены и цели реального ввода через E4X.
package demo
{
    import flash.display.Sprite;
    import flash.events.MouseEvent;

    public class FilterProject extends Sprite
    {
        public function FilterProject()
        {
            var items:XMLList = FilterCatalog.items();
            var chosen:XMLList = items.(@id == "b" || @id == "d");
            var prices:XMLList = items.(price > 2);
            trace("filter|" + chosen.length() + "|" + chosen[0].@id + "|" + chosen[1].@id +
                "|" + (prices[0] === items[1]) + "|" + (prices[1] === items[3]));
            trace("empty|" + items.(@id == "missing").length());

            var score:Object = {n: 4, extra: 2};
            var inner:Object = {n: 7};
            var read:Function;
            with (score)
            {
                with (inner)
                {
                    read = function():* { return n + extra; };
                }
            }
            inner.n = 8;
            trace("scope|" + read());

            try
            {
                with (null)
                {
                    trace("unreachable");
                }
            }
            catch (error:TypeError)
            {
                trace("caught|" + error.errorID);
            }
            for each (var item:XML in chosen)
            {
                var cell:Sprite = new Sprite();
                cell.name = String(item.@id);
                cell.x = Number(item.price) * 10;
                cell.y = 10;
                cell.graphics.beginFill(0x224466);
                cell.graphics.drawRect(0, 0, 12, 10);
                cell.graphics.endFill();
                addChild(cell);
            }
            var text:String = "stencil";
            with (text)
            {
                read = function():* { return length; };
            }
            trace("string|" + read());
            with (Math)
            {
                trace("math|" + ceil(3.2));
            }
            stage.addEventListener(MouseEvent.MOUSE_DOWN, press);
        }

        private function press(event:MouseEvent):void
        {
            trace("press|" + (event.target === stage ? "-" : event.target.name) + "|" + event.localX);
        }
    }
}
