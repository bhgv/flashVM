// Copyright (c) 2026 bhgv
// EN: Instantiate a Flex embedded class and verify its relocated bitmap fill.
// RU: Создать встроенный класс Flex и проверить перенумерованную растровую заливку.
package art
{
    import flash.display.BitmapData;
    import flash.display.MovieClip;
    import flash.display.SimpleButton;
    import flash.utils.getQualifiedClassName;

    public final class Panel
    {
        [Embed(source="Tile.swf", symbol="Tile")]
        private static const Tile:Class;


        // EN: Draw the Flex sprite, check its class and pixels, and return its frame count plus child x.
        // RU: Нарисовать спрайт Flex, проверить класс и пиксели, вернуть число кадров плюс x дочернего объекта.
        public static function sample():Number
        {
            if (!(Tile is Class) || !(MovieClip is Class) || ({} as Class) != null)
            {
                throw "embedded class lost its identity";
            }
            var clip:MovieClip = new Tile();
            var pixels:BitmapData = new BitmapData(40, 8, false, 0);
            pixels.draw(clip);
            if (pixels.getPixel(1, 1) != 0x80e100)
            {
                throw "SWC bitmap fill was not relocated";
            }
            if (pixels.getPixel(11, 1) != 0x2040e0)
            {
                throw "SWC glyph font was not relocated";
            }
            var middle:uint = pixels.getPixel(20, 1);
            var middleOutside:uint = pixels.getPixel(23, 1);
            var end:uint = pixels.getPixel(28, 1);
            var endOutside:uint = pixels.getPixel(31, 1);
            if (middle != 0x80e100 || middleOutside != 0 || end != 0x80e100 || endOutside != 0)
            {
                throw "SWC morph bitmap or placement ratio was not preserved: " +
                    [middle, middleOutside, end, endOutside].join(",");
            }
            var button:SimpleButton = clip.getChildAt(4) as SimpleButton;
            if (button == null || !button.enabled || button is MovieClip ||
                getQualifiedClassName(button) != "flash.display::SimpleButton" || pixels.getPixel(35, 1) != 0xf02030)
            {
                throw "SWC button class or visual states were not preserved";
            }
            button.enabled = false;
            if (button.enabled)
            {
                throw "SWC button ignored enabled";
            }
            pixels.dispose();
            return clip.totalFrames + clip.getChildAt(0).x;
        }
    }
}
