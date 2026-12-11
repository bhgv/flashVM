// Copyright (c) 2026 bhgv
// EN: Reorder authored and dynamic display objects for SWF 9 playback and raster checks.
// RU: Переставить авторские и динамические объекты для проверки SWF 9 и растра.
package demo
{
    import flash.display.DisplayObject;
    import flash.display.Graphics;
    import flash.display.Loader;
    import flash.display.MovieClip;
    import flash.display.Shape;
    import flash.display.Sprite;

    public final class OrderMovie extends MovieClip
    {
        // EN: Exercise both a real timeline mask and the dynamic AS3 display list.
        // RU: Проверить настоящую маску таймлайна и динамический список AS3.
        public function OrderMovie()
        {
            var maskClip:MovieClip = getChildByName("orderMask") as MovieClip;
            if (maskClip != null)
            {
                var red:MovieClip = getChildByName("orderRed") as MovieClip;
                var blue:MovieClip = getChildByName("orderBlue") as MovieClip;
                block(maskClip.graphics, 0, 2, 2, 6, 9);
                block(red.graphics, 0xff0000, 2, 2, 12, 9);
                block(blue.graphics, 0x0000ff, 0, 0, 20, 13);
                swapChildren(red, blue);
                setChildIndex(maskClip, 2);
                trace("authored", getChildAt(0) === blue, getChildAt(1) === red, getChildAt(2) === maskClip);
            }
            dynamicOrder();
        }


        // EN: Add a solid panel whose interior pixels have the supplied RGB value.
        // RU: Добавить прямоугольник с заданным цветом RGB внутренних пикселей.
        private function block(pen:Graphics, color:uint, x:Number, y:Number, width:Number, height:Number):void
        {
            pen.beginFill(color);
            pen.drawRect(x, y, width, height);
            pen.endFill();
        }


        // EN: Move, swap and transfer visible children using typed and extracted native methods.
        // RU: Перемещать и переносить видимых потомков типов AS3, включая извлечённые методы.
        private function dynamicOrder():void
        {
            var left:Sprite = new Sprite();
            left.y = 18;
            var right:Sprite = new Sprite();
            right.x = 28;
            right.y = 18;
            addChild(left);
            addChild(right);
            var amber:Shape = new Shape();
            amber.name = "twin";
            block(amber.graphics, 0xcc5500, 0, 0, 18, 12);
            var green:Shape = new Shape();
            green.name = "twin";
            block(green.graphics, 0x009900, 4, 0, 12, 12);
            var violet:Shape = new Shape();
            block(violet.graphics, 0x6600cc, 10, 0, 10, 12);
            left.addChild(amber);
            trace("insert", left.addChildAt(green, 0) === green, left.getChildByName("twin") === green);
            left.addChild(violet);
            var swap:Function = left.swapChildren;
            swap(violet, green);
            var lane:* = left;
            var swapAt:String = "swapChildrenAt";
            lane[swapAt](0, 1);
            left.setChildIndex(green, 0);
            left.addChild(amber);
            left.addChildAt(violet, left.numChildren);
            trace("reorder", swap.length, left.getChildAt(0) === green, left.getChildIndex(amber),
                left.getChildAt(2) === violet, left.getChildByName("twin") === green);

            var tagged:MovieClip = new MovieClip();
            tagged.name = "movable";
            tagged.x = 1;
            block(tagged.graphics, 0x0088cc, 0, 0, 8, 8);
            left.addChild(tagged);
            verifyFailures(left, right, tagged);
            var insert:Function = right.addChildAt;
            trace("transfer", insert.length, insert(tagged, 0) === tagged, tagged.parent === right,
                !left.contains(tagged), left.getChildByName("movable") === null, right.getChildAt(0) === tagged,
                tagged.x, tagged.currentFrame);
            left.swapChildrenAt(0, 2);
            trace("final", left.numChildren, left.getChildAt(0) === violet, left.getChildAt(1) === amber,
                left.getChildAt(2) === green, left.getChildByName("twin") === amber, "addChildAt" in right);
        }


        // EN: Verify that rejected edits preserve both parents and all current placements.
        // RU: Проверить, что отклонённые изменения сохраняют родителей и размещения.
        private function verifyFailures(left:Sprite, right:Sprite, tagged:DisplayObject):void
        {
            try
            {
                right.addChildAt(tagged, 1);
            }
            catch (bounds:RangeError)
            {
                trace("bounds", bounds.errorID, tagged.parent === left, left.numChildren, right.numChildren);
            }
            try
            {
                right.setChildIndex(tagged, 0);
            }
            catch (parentError:ArgumentError)
            {
                trace("foreign", parentError.errorID);
            }
            try
            {
                left.addChild(this);
            }
            catch (cycle:ArgumentError)
            {
                trace("cycle", cycle.errorID, left.parent === this);
            }
            try
            {
                var loader:Loader = new Loader();
                loader.addChild(tagged);
            }
            catch (loaderError:Error)
            {
                trace("loader", loaderError.errorID, tagged.parent === left);
            }
        }
    }
}
