/* Copyright (c) 2026 bhgv
 * EN: Verify typed filter copies, raster pixels and cache lifetime.
 * RU: Проверить типизированные копии фильтров, пиксели и время жизни кэша.
 */
package demo
{
    import flash.display.BitmapData;
    import flash.display.Shape;
    import flash.display.Sprite;
    import flash.events.Event;
    import flash.filters.BitmapFilter;
    import flash.filters.BlurFilter;
    import flash.filters.ColorMatrixFilter;
    import flash.geom.Point;
    import flash.utils.getQualifiedSuperclassName;

    public class FiltersMovie extends Sprite
    {
        private var card:Shape;
        private var count:int;


        /* EN: Prepare a filtered shape and check detached copies and bitmap writes.
         * RU: Подготовить фигуру с фильтрами и проверить независимые копии и растровые операции. */
        public function FiltersMovie()
        {
            card = new Shape();
            card.graphics.beginFill(0x225566);
            card.graphics.drawRect(2, 2, 10, 10);
            card.graphics.endFill();
            addChild(card);
            var color:ColorMatrixFilter = new ColorMatrixFilter();
            color.matrix = [
                0, 0, 0, 0, 0,
                0, 1, 0, 0, 0,
                1, 0, 0, 0, 0,
                0, 0, 0, 1, 0
            ];
            var blur:BlurFilter = new BlurFilter(2, 2, 1);
            var filters:Array = [color, blur];
            card.filters = filters;
            filters.pop();
            blur.blurX = 12;
            var detached:Array = card.filters;
            var copy:BlurFilter = detached[1] as BlurFilter;
            copy.quality = 3;
            var duplicate:Function = color.clone;
            trace("copies|" + (card.cacheAsBitmap && detached.length == 2) +
                "|" + (card.filters[1].blurX === 2 && card.filters[1].quality === 1) +
                "|" + (duplicate() is BitmapFilter && detached[0] !== color &&
                    getQualifiedSuperclassName(copy) == "flash.filters::BitmapFilter"));
            var source:BitmapData = new BitmapData(2, 2, true, 0xff225566);
            var result:BitmapData = new BitmapData(2, 2, true, 0);
            result.applyFilter(source, source.rect, new Point(), color);
            trace("pixel|" + (result.getPixel32(1, 1) == uint(0xff005522)) +
                "|" + (source.generateFilterRect(source.rect, copy).width > source.width));
            addEventListener(Event.ENTER_FRAME, tick);
        }


        /* EN: Change the filter list on successive frames and observe cache state.
         * RU: Менять список фильтров на следующих кадрах и наблюдать состояние кэша. */
        private function tick(event:Event):void
        {
            ++count;
            if (count == 2)
            {
                card.filters = [];
                trace("reset|" + !card.cacheAsBitmap + "|" + (card.filters.length == 0));
            }
            else if (count == 3)
            {
                card.cacheAsBitmap = true;
                card.filters = [new ColorMatrixFilter()];
                card.filters = null;
                trace("preference|" + card.cacheAsBitmap + "|" + (card.filters.length == 0));
            }
        }
    }
}
