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
    import flash.filters.BevelFilter;
    import flash.filters.BitmapFilterQuality;
    import flash.filters.BitmapFilterType;
    import flash.filters.ConvolutionFilter;
    import flash.filters.DisplacementMapFilter;
    import flash.filters.DisplacementMapFilterMode;
    import flash.filters.DropShadowFilter;
    import flash.filters.GlowFilter;
    import flash.filters.GradientBevelFilter;
    import flash.filters.GradientGlowFilter;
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
            families(source);
            addEventListener(Event.ENTER_FRAME, tick);
        }


        /* EN: Copy typed filter snapshots and exercise the convolution pixel kernel.
         * RU: Проверить типы копий фильтров и ядро свёртки на пикселях. */
        private function families(source:BitmapData):void
        {
            var shadow:DropShadowFilter = new DropShadowFilter(3, 0, 0x112233);
            var glow:GlowFilter = new GlowFilter(0x443322);
            var bevel:BevelFilter = new BevelFilter();
            bevel.type = BitmapFilterType.OUTER;
            var gradient:GradientGlowFilter = new GradientGlowFilter(2, 0, [0, 0xffffff], [0, 1], [0, 255]);
            var ridge:GradientBevelFilter = new GradientBevelFilter();
            ridge.quality = BitmapFilterQuality.HIGH;
            var kernel:ConvolutionFilter = new ConvolutionFilter(1, 1, [0]);
            var displacement:DisplacementMapFilter = new DisplacementMapFilter(source, new Point(1, 2), 1, 2, 0, 0,
                DisplacementMapFilterMode.CLAMP);
            var holder:Shape = new Shape();
            holder.filters = [shadow, glow, bevel, gradient, ridge, kernel, displacement];
            var copies:Array = holder.filters;
            var moved:DisplacementMapFilter = copies[6] as DisplacementMapFilter;
            trace("families|" + (copies[0] is DropShadowFilter && copies[1] is GlowFilter && copies[2] is BevelFilter) +
                "|" + (copies[3] is GradientGlowFilter && copies[4] is GradientBevelFilter && copies[5] is ConvolutionFilter) +
                "|" + (moved is BitmapFilter && moved.mapBitmap === source && moved.mapPoint.y == 2 &&
                    moved.mode == DisplacementMapFilterMode.CLAMP));
            glow.color = 0;
            trace("shade|" + (copies[0].color == 0x112233 && copies[1].color == 0x443322 && copies[2].type == "outer") +
                "|" + (copies[3].ratios[1] == 255 && copies[4].quality == 3 && (shadow.clone() is DropShadowFilter)));
            var result:BitmapData = source.clone();
            result.applyFilter(source, source.rect, new Point(), kernel);
            trace("kernel|" + (result.getPixel32(1, 1) == uint(0xff000000)));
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
