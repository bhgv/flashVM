/* Copyright (c) 2026 bhgv
 * EN: Verify display state, stroke bounds and the Loader-owned display list.
 * RU: Сверить состояние сцены, границы обводки и владение деревом Loader.
 */
package demo
{
    import flash.display.Bitmap;
    import flash.display.BitmapData;
    import flash.display.DisplayObject;
    import flash.display.Graphics;
    import flash.display.Loader;
    import flash.display.LoaderInfo;
    import flash.display.MovieClip;
    import flash.display.Sprite;
    import flash.geom.Rectangle;

    public final class Player9SceneMembersMovie extends MovieClip
    {


        /* EN: Exercise each family once on the main display tree.
         * RU: Проверить каждое семейство на основном дереве сцены. */
        public function Player9SceneMembersMovie()
        {
            geometry();
            inputModes();
            loadedList();
            bitmaps();
        }


        /* EN: Separate intrinsic fill bounds, stroked bounds and parent coordinates.
         * RU: Различить границы заливки, обводки и границы в координатах родителя. */
        private function geometry():void
        {
            var child:Sprite = new Sprite();
            var art:DisplayObject = child;
            var pen:Graphics = child.graphics;
            pen.beginFill(0xff0000);
            pen.lineStyle(4, 0x0000ff);
            pen.drawRect(5, 6, 20, 10);
            pen.endFill();
            child.x = 30;
            child.y = 40;
            addChild(child);
            var local:Rectangle = art.getRect(child);
            var world:Rectangle = art.getRect(this);
            var stroke:Rectangle = art.getBounds(child);
            trace("rect", child.graphics === pen, local.x, local.y, local.width, local.height,
                world.x, world.y, stroke.width, stroke.height, art.getRect(null).equals(local),
                art.getBounds(null).equals(stroke));
            var hitError:int;
            try
            {
                art.hitTestObject(null);
            }
            catch (error:TypeError)
            {
                hitError = error.errorID;
            }
            trace("null hit", hitError);
            art.alpha = 0.5;
            art.rotation = 90;
            var turned:Rectangle = art.getRect(this);
            trace("transformed", art.alpha, art.rotation, Math.round(turned.width), Math.round(turned.height));
        }


        /* EN: Round-trip input policy through its declaring classes and compare native hitArea identity.
         * RU: Проверить политику ввода через классы объявления и идентичность нативного hitArea. */
        private function inputModes():void
        {
            var item:MovieClip = new MovieClip();
            var shape:Sprite = new Sprite();
            trace("input default", item.enabled, item.buttonMode, item.mouseEnabled, item.mouseChildren,
                item.focusRect === null, item.hitArea === null);
            item.enabled = false;
            item.buttonMode = true;
            item.mouseEnabled = false;
            item.mouseChildren = false;
            item.focusRect = true;
            item.hitArea = shape;
            trace("input changed", item.enabled, item.buttonMode, item.mouseEnabled, item.mouseChildren,
                item.focusRect, item.hitArea === shape);
            item.hitArea = null;
            item.focusRect = null;
            trace("input reset", item.hitArea === null, item.focusRect === null);
        }


        /* EN: Check the documented refusal of direct Loader child operations and preserve its list.
         * RU: Проверить отказ прямых операций с потомками Loader и сохранение его списка. */
        private function loadedList():void
        {
            var loader:Loader = new Loader();
            var info:LoaderInfo = loader.contentLoaderInfo;
            var child:Sprite = new Sprite();
            denied(function():void { loader.addChild(child); });
            denied(function():void { loader.addChildAt(child, 0); });
            denied(function():void { loader.removeChild(child); });
            denied(function():void { loader.removeChildAt(0); });
            denied(function():void { loader.setChildIndex(child, 0); });
            trace("loader", loader.numChildren, child.parent === null, info.loader === loader, info.content === null);
        }


        /* EN: Report the typed error code from one prohibited mutation.
         * RU: Вывести типизированный код ошибки одной запрещённой операции. */
        private function denied(mutate:Function):void
        {
            var id:int;
            try
            {
                mutate();
            }
            catch (error:Error)
            {
                id = error.errorID;
            }
            trace("loader denied", id);
        }


        /* EN: Check non-square dimensions and controlled sampling on the attached Bitmap.
         * RU: Сверить разные ширину и высоту и настройку выборки присоединённого Bitmap. */
        private function bitmaps():void
        {
            var pixels:BitmapData = new BitmapData(2, 3, true, 0xff123456);
            var image:Bitmap = new Bitmap(pixels);
            addChild(image);
            image.pixelSnapping = "never";
            trace("bitmap", pixels.width, pixels.height, image.pixelSnapping, image.bitmapData === pixels);
        }
    }
}
