// Copyright (c) 2026 bhgv
// EN: Request standard pointer shapes without touching the native window.
// RU: Запросить стандартные формы, не обращаясь к нативному окну.
package
{
    import flash.display.MovieClip;
    import flash.system.ApplicationDomain;
    import flash.ui.Mouse;
    import flash.ui.MouseCursor;

    public final class CursorMovie extends MovieClip
    {
        public function CursorMovie()
        {
            super();
            stop();
            trace("constants", MouseCursor.AUTO, MouseCursor.ARROW, MouseCursor.BUTTON,
                MouseCursor.HAND, MouseCursor.IBEAM);
            trace("reflected", ApplicationDomain.currentDomain.hasDefinition("flash.ui.MouseCursor"));
            trace("initial", Mouse.cursor);
            Mouse.cursor = MouseCursor.HAND;
            trace("hand", Mouse.cursor);
            Mouse.hide();
            Mouse.cursor = MouseCursor.IBEAM;
            try
            {
                Mouse.cursor = "invalid";
            }
            catch (error:ArgumentError)
            {
                trace("invalid", error.errorID);
            }
            trace("final", Mouse.cursor);
            trace("persistent", capability("supportsCursor"));
            trace("native", capability("supportsNativeCursor"));
            trace("write persistent", writeCapability("supportsCursor"));
            trace("write native", writeCapability("supportsNativeCursor"));
        }

        // EN: Neither unavailable nor read-only properties may be assigned.
        // RU: Нельзя записывать недоступные свойства и свойства только для чтения.
        private function writeCapability(name:String):int
        {
            try
            {
                Mouse[name] = true;
            }
            catch (error:ReferenceError)
            {
                return error.errorID;
            }
            return 0;
        }

        // EN: Older profiles do not expose newer properties.
        // RU: Старые профили не предоставляют поздние свойства.
        private function capability(name:String):String
        {
            try
            {
                var value:* = Mouse[name];
                return value === undefined ? "absent" : String(value);
            }
            catch (error:ReferenceError)
            {
                return "absent " + error.errorID;
            }
        }
    }
}
