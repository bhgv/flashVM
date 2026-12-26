// Copyright (c) 2026 bhgv
// EN: Query faces registered by a C host, not discovered on the operating system.
// RU: Запросить шрифты, зарегистрированные C-хостом, без поиска в системе.
package
{
    import flash.display.MovieClip;
    import flash.text.engine.ElementFormat;
    import flash.text.engine.FontDescription;
    import flash.text.engine.FontMetrics;
    import flash.text.engine.TextElement;


    // EN: The companion test host installs regular and bold face slots.
    // RU: Тестовый хост устанавливает обычное и жирное начертания.
    public final class DeviceMetricsMovie extends MovieClip
    {
        public var lineSource:TextElement; // EN: Host layout input. RU: Вход раскладки хоста.

        // EN: Read exact style/size and check no fallback to another style.
        // RU: Прочитать точное начертание/размер и проверить отсутствие подстановки.
        public function DeviceMetricsMovie()
        {
            super();
            var format:ElementFormat = new ElementFormat(new FontDescription("FVM Device", "bold"), 20);
            var metrics:FontMetrics = format.getFontMetrics();
            trace("host", metrics.emBox.y, metrics.emBox.width, isNaN(metrics.subscriptScale));
            format.fontSize = 10;
            var smaller:FontMetrics = format.getFontMetrics();
            trace("size", smaller.emBox.y, smaller.emBox.width, metrics.emBox.width);
            // EN: A real managed leaf for the host to compose after GC.
            // RU: Реальный управляемый лист для компоновки хостом после сборки мусора.
            var lineFormat:ElementFormat = new ElementFormat(new FontDescription("FVM Device", "bold"),
                20, 0x123456, 0.75);
            lineSource = new TextElement("A\uD83D\uDFE5\r\n\u0411\tA", lineFormat);
            trace("line source", lineSource.text.length, lineSource.elementFormat.locked);
            try
            {
                var absent:ElementFormat = new ElementFormat(new FontDescription("FVM Device", "normal", "italic"));
                absent.getFontMetrics();
            }
            catch (missing:Error)
            {
                trace("style absent", missing.errorID);
            }
        }
    }
}
