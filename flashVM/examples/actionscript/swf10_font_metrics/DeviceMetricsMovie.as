// Copyright (c) 2026 bhgv
// EN: Query faces registered by a C host, not discovered on the operating system.
// RU: Запросить шрифты, зарегистрированные C-хостом, без поиска в системе.
package
{
    import flash.display.MovieClip;
    import flash.text.engine.ElementFormat;
    import flash.text.engine.FontDescription;
    import flash.text.engine.FontMetrics;


    // EN: The companion test host installs regular and bold face slots.
    // RU: Тестовый хост устанавливает обычное и жирное начертания.
    public final class DeviceMetricsMovie extends MovieClip
    {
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
