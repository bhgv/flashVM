// Copyright (c) 2026 bhgv
// EN: Source-built ShaderFilter properties and bitmap extent regression.
// RU: Свойства ShaderFilter и регрессия границ растра из исходника.
package
{
    import flash.display.BitmapData;
    import flash.display.MovieClip;
    import flash.display.Shader;
    import flash.filters.BitmapFilter;
    import flash.filters.ShaderFilter;
    import flash.geom.Point;
    import flash.geom.Rectangle;


    public final class ShaderFilterMovie extends MovieClip
    {
        public function ShaderFilterMovie()
        {
            super();
            var filter:ShaderFilter = new ShaderFilter();
            trace("default", filter is BitmapFilter, filter.shader == null,
                filter.leftExtension, filter.topExtension, filter.rightExtension, filter.bottomExtension);
            var shader:Shader = new Shader();
            filter.shader = shader;
            trace("identity", filter.shader === shader, new ShaderFilter(shader).shader === shader,
                filter.clone() == null);

            // EN: The whole bitmap determines the filter rectangle.
            // RU: Прямоугольник фильтра определяется целым растром.
            var bitmap:BitmapData = new BitmapData(100, 80, true, 0xff102030);
            var area:Rectangle = new Rectangle(8, 9, 2, 3);
            show("zero", bitmap.generateFilterRect(area, filter));
            filter.leftExtension = 5;
            filter.topExtension = 6;
            filter.rightExtension = 7;
            filter.bottomExtension = 8;
            show("extended", bitmap.generateFilterRect(area, filter));
            show("outside", bitmap.generateFilterRect(new Rectangle(200, 200, 1, 1), filter));
            filter.leftExtension = -4;
            filter.topExtension = -10;
            filter.rightExtension = -3;
            filter.bottomExtension = -80;
            show("signed", bitmap.generateFilterRect(area, filter));

            // EN: Unsupported subrect/extension and display paths must not pretend to succeed.
            // RU: Неподдержанные подобласть/расширения и сцена не должны имитировать успех.
            try
            {
                bitmap.applyFilter(bitmap, area, new Point(), filter);
                trace("unexpected apply");
            }
            catch (e:Error)
            {
                trace("raster blocked", bitmap.getPixel32(0, 0).toString(16));
            }
            try
            {
                this.filters = [filter];
                trace("unexpected display");
            }
            catch (e:Error)
            {
                trace("display blocked", this.filters.length);
            }
        }


        // EN: Display typed Rectangle components. / RU: Вывести поля Rectangle.
        private function show(label:String, bounds:Rectangle):void
        {
            trace(label, bounds.x, bounds.y, bounds.width, bounds.height);
        }
    }
}
