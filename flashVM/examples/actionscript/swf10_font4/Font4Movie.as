// Copyright (c) 2026 bhgv
// EN: Query the embedded CFF face after the loader has released its temporary data.
// RU: Проверить CFF после освобождения временных данных загрузчика.
package
{
    import flash.display.MovieClip;
    import flash.events.Event;
    import flash.text.Font;
    import flash.text.FontType;
    import flash.text.engine.FontDescription;
    import flash.text.engine.ElementFormat;
    import flash.text.engine.FontMetrics;
    import flash.text.engine.FontLookup;
    import flash.text.engine.FontPosture;
    import flash.text.engine.FontWeight;


    // EN: The companion packer inserts tag 91 before the document class.
    // RU: Упаковщик вставляет тег 91 перед классом документа.
    public final class Font4Movie extends MovieClip
    {
        private var request:FontDescription; // Kept across GC / Удерживается при GC.
        private var face:Font; // Retained across frames / Хранится между кадрами.
        private var metrics:FontMetrics; // Metric snapshot / Снимок метрик.
        private var ticks:int = 0; // Frame counter / Счётчик кадров.


        // EN: Enumerate the local dictionary once and keep a managed wrapper.
        // RU: Один раз прочитать каталог и сохранить управляемую обёртку.
        public function Font4Movie()
        {
            super();
            // EN: Match the dictionary before calling registerFont.
            // RU: Проверить словарь до вызова registerFont.
            request = new FontDescription("FVM Shapes", FontWeight.BOLD,
                FontPosture.ITALIC, FontLookup.EMBEDDED_CFF);
            trace("local", FontDescription.isFontCompatible(request.fontName,
                request.fontWeight, request.fontPosture));
            var linked:Font = new ShapesFont();
            Font.registerFont(ShapesFont);
            Font.registerFont(ShapesFont);
            trace("linked", linked.fontName, linked.hasGlyphs("A"));
            var entries:Array = Font.enumerateFonts(false);
            trace("faces", entries.length, FontType.EMBEDDED_CFF);
            var options:Object = FontType;
            trace("constant", "EMBEDDED_CFF" in options, options.hasOwnProperty("EMBEDDED_CFF"),
                options.propertyIsEnumerable("EMBEDDED_CFF"));
            face = entries[0] as Font;
            trace(face.fontName, face.fontStyle, face.fontType);
            // EN: Measure an embedded face without a device registration.
            // RU: Измерить встроенный шрифт без регистрации системного.
            var format:ElementFormat = new ElementFormat(request, 20);
            metrics = format.getFontMetrics();
            var second:FontMetrics = format.getFontMetrics();
            trace("metrics", metrics is FontMetrics, metrics.emBox.x, metrics.emBox.y,
                metrics.emBox.width, metrics.emBox.height, metrics != second,
                metrics.emBox != second.emBox);
            trace("unknown", isNaN(metrics.strikethroughOffset), isNaN(metrics.subscriptScale));
            format.fontSize = 40;
            second = format.getFontMetrics();
            trace("scaled", second.emBox.y, second.emBox.width, metrics.emBox.width);
            second.emBox.x = 7;
            trace("independent", metrics.emBox.x, second.emBox.x);
            addEventListener(Event.EXIT_FRAME, inspectFace);
        }


        // EN: The runner collects garbage between frames. Test exact coverage on
        // the second exit, including a supplementary character and a missing glyph.
        // RU: Между кадрами тест запускает GC. При втором выходе проверить
        // покрытие, включая символ вне BMP и отсутствующий глиф.
        private function inspectFace(event:Event):void
        {
            if (++ticks == 2)
            {
                trace("styles", FontDescription.isFontCompatible("fvm shapes", "bold", "italic"),
                    FontDescription.isFontCompatible(request.fontName, "bold", "normal"),
                    FontDescription.isFontCompatible(request.fontName, "normal", "italic"),
                    FontDescription.isFontCompatible("Missing", "bold", "italic"));
                trace("coverage", face.hasGlyphs("AБ"), face.hasGlyphs("Z"),
                    face.hasGlyphs("🟥"), face.hasGlyphs(""));
                trace("metricGC", metrics.emBox.y, metrics.emBox.width);
                removeEventListener(Event.EXIT_FRAME, inspectFace);
            }
        }
    }


    // EN: SymbolClass binds this font subclass to dictionary character 42.
    // RU: SymbolClass связывает этот подкласс шрифта с символом 42.
    public final class ShapesFont extends Font
    {


        // EN: The native base supplies the face. RU: Нативный класс предоставляет шрифт.
        public function ShapesFont()
        {
            super();
        }
    }
}
