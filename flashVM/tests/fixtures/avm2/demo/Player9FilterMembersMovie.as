// Copyright (c) 2026 bhgv
// EN: Check Player 9 filter fields and independent clone snapshots.
// RU: Проверить свойства фильтров Player 9 и независимость снимков clone.
package demo
{
    import flash.display.BitmapData;
    import flash.display.BitmapDataChannel;
    import flash.display.Sprite;
    import flash.filters.BevelFilter;
    import flash.filters.BitmapFilter;
    import flash.filters.BlurFilter;
    import flash.filters.ColorMatrixFilter;
    import flash.filters.ConvolutionFilter;
    import flash.filters.DisplacementMapFilter;
    import flash.filters.DropShadowFilter;
    import flash.filters.GlowFilter;
    import flash.filters.GradientBevelFilter;
    import flash.filters.GradientGlowFilter;
    import flash.geom.Point;
    import flash.utils.getQualifiedClassName;


    public final class Player9FilterMembersMovie extends Sprite
    {
        // EN: Use different inputs for adjacent fields and for the original after cloning.
        // RU: Использовать разные значения для соседних свойств и для оригинала после clone.
        public function Player9FilterMembersMovie()
        {
            check(new BlurFilter(), BlurFilter, [
                ["blurX", 3, 5], ["blurY", 7, 9], ["quality", 2, 3]
            ]);
            var shadow:DropShadowFilter = new DropShadowFilter(6, 90, 0x112233, 0.3);
            same("constructor distance", shadow.distance, 6);
            same("constructor alpha", shadow.alpha, 0.3);
            check(shadow, DropShadowFilter, [
                ["distance", 3, 5], ["angle", 90, 180], ["color", 0x214365, 0x123456],
                ["alpha", 0.25, 0.5], ["blurX", 7, 9], ["blurY", 13, 11],
                ["strength", 1.5, 2.5], ["quality", 2, 3], ["inner", true, false],
                ["knockout", false, true], ["hideObject", true, false]
            ]);
            check(new GlowFilter(), GlowFilter, [
                ["color", 0x214365, 0x123456], ["alpha", 0.25, 0.5], ["blurX", 7, 9],
                ["blurY", 13, 11], ["strength", 1.5, 2.5], ["quality", 2, 3],
                ["inner", true, false], ["knockout", false, true]
            ]);
            check(new BevelFilter(), BevelFilter, [
                ["distance", 3, 5], ["angle", 90, 180], ["highlightColor", 0x214365, 0x123456],
                ["highlightAlpha", 0.25, 0.5], ["shadowColor", 0xabcdef, 0xfedcba],
                ["shadowAlpha", 0.75, 1], ["blurX", 7, 9], ["blurY", 13, 11],
                ["strength", 1.5, 2.5], ["quality", 2, 3], ["type", "outer", "full"],
                ["knockout", true, false]
            ]);
            var first:Array = [0x112233, 0x445566];
            var alpha:Array = [0.25, 0.75];
            var ratio:Array = [16, 240];
            var gradient:Array = [
                ["distance", 3, 5], ["angle", 90, 180], ["colors", first, [0xabcdef, 0x123456]],
                ["alphas", alpha, [0.5, 1]], ["ratios", ratio, [0, 255]],
                ["blurX", 7, 9], ["blurY", 13, 11], ["strength", 1.5, 2.5],
                ["quality", 2, 3], ["type", "outer", "full"], ["knockout", true, false]
            ];
            var glow:GradientGlowFilter = new GradientGlowFilter(4, 45, first, alpha, ratio);
            same("constructor alphas", glow.alphas, alpha);
            check(glow, GradientGlowFilter, gradient);
            check(new GradientBevelFilter(4, 45, first, alpha, ratio), GradientBevelFilter, gradient);
            check(new ConvolutionFilter(), ConvolutionFilter, [
                ["matrixX", 2, 3], ["matrixY", 3, 2], ["matrix", [1, 2, 3, 4, 5, 6], [6, 5, 4, 3, 2, 1]],
                ["divisor", 4, 8], ["bias", 1, 7], ["preserveAlpha", true, false],
                ["clamp", false, true], ["color", 0x214365, 0x123456], ["alpha", 0.25, 0.5]
            ]);
            check(new ColorMatrixFilter(), ColorMatrixFilter, [
                ["matrix", [1, 0, 0, 0, 2, 0, 1, 0, 0, 3, 0, 0, 1, 0, 4, 0, 0, 0, 1, 5],
                [0.5, 0, 0, 0, 0, 0, 0.5, 0, 0, 0, 0, 0, 0.5, 0, 0, 0, 0, 0, 1, 0]]
            ]);
            var map:DisplacementMapFilter = new DisplacementMapFilter(null, null, 0, 0, 0, 0, "color", 0x654321, 0.3);
            same("constructor color", map.color, 0x654321);
            same("constructor alpha", map.alpha, 0.3);
            check(map, DisplacementMapFilter, [
                ["mapBitmap", new BitmapData(2, 3), new BitmapData(4, 5)],
                ["mapPoint", new Point(2, 3), new Point(5, 7)],
                ["componentX", BitmapDataChannel.RED, BitmapDataChannel.GREEN],
                ["componentY", BitmapDataChannel.BLUE, BitmapDataChannel.ALPHA],
                ["scaleX", 5, 7], ["scaleY", -9, 11], ["mode", "clamp", "color"],
                ["color", 0x214365, 0x123456], ["alpha", 0.25, 0.5]
            ]);
        }


        // EN: Run real computed writes/reads and verify that the concrete clone retains its snapshot.
        // RU: Выполнить вычисляемые записи и чтения и проверить снимок конкретного клона.
        private function check(filter:BitmapFilter, type:Class, cases:Array):void
        {
            var target:* = filter;
            var pair:Array;
            for each (pair in cases)
            {
                target[pair[0]] = pair[1];
            }
            var snapshot:* = filter.clone();
            if (!(snapshot is type) || snapshot === target)
            {
                throw new Error("Wrong clone for " + type);
            }
            for each (pair in cases)
            {
                same(pair[0], target[pair[0]], pair[1]);
            }
            for each (pair in cases)
            {
                target[pair[0]] = pair[2];
            }
            for each (pair in cases)
            {
                same(pair[0], target[pair[0]], pair[2]);
                same(pair[0], snapshot[pair[0]], pair[1]);
            }
            trace(getQualifiedClassName(filter) + "|" + cases.length);
        }


        // EN: Compare arrays by element, copied points by coordinate and other properties exactly.
        // RU: Сравнить массивы по элементам, скопированные точки по координатам и остальные свойства точно.
        private function same(name:String, actual:*, expected:*):void
        {
            if (expected is Array)
            {
                var values:Array = actual as Array;
                if (values && values.length == expected.length)
                {
                    for (var index:int = 0; index < values.length; ++index)
                    {
                        if (values[index] !== expected[index])
                        {
                            trace(name, index, values[index], expected[index]);
                            throw new Error("Filter array element differs");
                        }
                    }
                    return;
                }
            }
            else if (expected is Point)
            {
                var point:Point = actual as Point;
                if (point && point.x === expected.x && point.y === expected.y)
                {
                    return;
                }
            }
            else if (actual === expected)
            {
                return;
            }
            trace(name, actual, expected);
            throw new Error("Filter property differs");
        }
    }
}
