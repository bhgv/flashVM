// Copyright (c) 2026 bhgv
// EN: Request standard pointer shapes without touching the native window.
// RU: Запросить стандартные формы, не обращаясь к нативному окну.
package
{
    import flash.display.MovieClip;
    import flash.display.BitmapData;
    import flash.utils.getQualifiedClassName;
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
            trace("register lookup", registrationLookup());
            trace("unregister call", unregisterAbsent());
            frameVector();

            // EN: A host may register a name before running this movie.
            // RU: Хост может зарегистрировать имя до запуска ролика.
            try
            {
                Mouse.cursor = "demo";
                var selected:String = Mouse.cursor;
                Mouse.cursor = MouseCursor.IBEAM;
                trace("custom copied", selected);
                Mouse.cursor = "demo";
                trace("custom", Mouse.cursor);
            }
            catch (error:ArgumentError)
            {
                trace("custom unavailable", error.errorID);
            }
        }

        // EN: Check both bound lookup and invocation without a static new class token.
        // RU: Проверить получение и вызов метода без статического маркера нового класса.
        private function registrationLookup():String
        {
            try
            {
                var method:* = Mouse["registerCursor"];
                return typeof method;
            }
            catch (e:ReferenceError)
            {
                return "absent " + e.errorID;
            }
        }

        private function unregisterAbsent():int
        {
            try
            {
                Mouse["unregisterCursor"]("unknown");
            }
            catch (e:Error)
            {
                return e.errorID;
            }
            return 0;
        }

        // EN: Exact nullable BitmapData vector, required for MouseCursorData.
        // RU: Точный nullable Vector.<BitmapData>, необходимый для MouseCursorData.
        private function frameVector():void
        {
            var images:Vector.<BitmapData> = new Vector.<BitmapData>(1);
            trace("frame null", images[0] === null);
            images[0] = new BitmapData(1, 1, true, 0x11223344);
            trace("frames", getQualifiedClassName(images), images[0].width, images[0].height);
            var untyped:Object = images;
            try
            {
                untyped[0] = "invalid";
            }
            catch (error:TypeError)
            {
                trace("bad frame", error.errorID);
            }
            trace("frame preserved", images[0].width);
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
