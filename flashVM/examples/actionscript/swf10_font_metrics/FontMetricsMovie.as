// Copyright (c) 2026 bhgv
// EN: Exercise SWF10 mutable metric snapshots without requiring a system font.
// RU: Проверить изменяемые снимки SWF10 без системного шрифта.
package
{
    import flash.display.MovieClip;
    import flash.geom.Rectangle;
    import flash.text.engine.ElementFormat;
    import flash.text.engine.FontDescription;
    import flash.text.engine.FontMetrics;


    // EN: Trace through both native dispatch paths.
    // RU: Получить трассу через оба пути нативного вызова.
    public final class FontMetricsMovie extends MovieClip
    {
        // EN: Check typed construction, reference ownership, reflection and failure.
        // RU: Проверить типы, удержание ссылок, рефлексию и отказ.
        public function FontMetricsMovie()
        {
            super();
            var box:Rectangle = new Rectangle(0, -16, 20, 20);
            var metrics:FontMetrics = new FontMetrics(box, -5, 1, 2, 1, 3, 0.5, -8, 0.6);
            trace("class", metrics is FontMetrics, metrics.constructor == FontMetrics,
                metrics.emBox == box, metrics.emBox.y, metrics.emBox.width);
            trace("numbers", metrics.strikethroughOffset, metrics.strikethroughThickness,
                metrics.underlineOffset, metrics.underlineThickness,
                metrics.subscriptOffset, metrics.subscriptScale,
                metrics.superscriptOffset, metrics.superscriptScale);
            metrics.emBox = new Rectangle(1, 2, 3, 4);
            metrics.underlineThickness = 2.5;
            trace("write", metrics.emBox.x, metrics.underlineThickness, box.y);
            var dynamicMetrics:Object = metrics;
            trace("fixed", "emBox" in dynamicMetrics, dynamicMetrics.hasOwnProperty("emBox"),
                dynamicMetrics.propertyIsEnumerable("emBox"), "lineGap" in dynamicMetrics);
            try
            {
                dynamicMetrics.emBox = "wrong";
            }
            catch (error:TypeError)
            {
                trace("type", error.errorID, metrics.emBox.width);
            }
            try
            {
                dynamicMetrics.unknown = 3;
            }
            catch (sealedError:ReferenceError)
            {
                trace("sealed", sealedError.errorID);
            }
            var format:ElementFormat = new ElementFormat(new FontDescription("FVM Missing Face"), 18);
            var dynamicFormat:Object = format;
            trace("method", "getFontMetrics" in dynamicFormat, dynamicFormat.hasOwnProperty("getFontMetrics"));
            try
            {
                format.getFontMetrics();
            }
            catch (missing:Error)
            {
                trace("missing", missing.errorID);
            }
            try
            {
                dynamicFormat.getFontMetrics(1);
            }
            catch (arity:ArgumentError)
            {
                trace("arity", arity.errorID);
            }
        }
    }
}
