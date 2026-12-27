// Copyright (c) 2026 bhgv
// EN: Inspect real host declarations and share the context's requested mode.
// RU: Проверить декларации хоста и общий запрос режима контекста.
package
{
    import flash.display.MovieClip;
    import flash.ui.Multitouch;
    import flash.ui.MultitouchInputMode;
    import flash.utils.getDefinitionByName;


    public final class MultitouchMovie extends MovieClip
    {
        public function MultitouchMovie()
        {
            super();
            stop();

            // EN: ASC's pinned stub has inputMode but not the capability getters.
            // RU: Закреплённая декларация ASC содержит inputMode, но не getters возможностей.
            var api:Object = getDefinitionByName("flash.ui::Multitouch");
            trace("class", api === Multitouch,
                getDefinitionByName("flash.ui::MultitouchInputMode") === MultitouchInputMode);
            trace("constants", MultitouchInputMode.GESTURE,
                MultitouchInputMode.TOUCH_POINT, MultitouchInputMode.NONE);
            trace("initial", Multitouch.inputMode);
            trace("host", api.maxTouchPoints, api.supportsTouchEvents,
                api.supportsGestureEvents, api.supportedGestures === null);

            // EN: Both access paths must see one mode, not separate dynamic properties.
            // RU: Оба пути должны видеть один режим, не разные динамические свойства.
            Multitouch.inputMode = MultitouchInputMode.TOUCH_POINT;
            trace("touch", api.inputMode);
            api.inputMode = MultitouchInputMode.GESTURE;
            trace("gesture", Multitouch.inputMode);
            var rejected:Boolean = false;
            try
            {
                api.inputMode = "unknown";
            }
            catch (error:ArgumentError)
            {
                rejected = true;
            }
            trace("invalid", rejected, Multitouch.inputMode);
            var readOnlyRejected:Boolean = false;
            try
            {
                api.maxTouchPoints = 99;
            }
            catch (error:ReferenceError)
            {
                readOnlyRejected = true;
            }
            trace("readonly", readOnlyRejected, api.maxTouchPoints);
            Multitouch.inputMode = MultitouchInputMode.NONE;
            trace("final", api.inputMode);
        }
    }
}
