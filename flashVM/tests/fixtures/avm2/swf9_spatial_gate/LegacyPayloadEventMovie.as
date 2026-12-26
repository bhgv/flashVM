// Copyright (c) 2026 bhgv
// EN: Independent Player 9 payload regression for the shared native event descriptor.
// RU: Независимая регрессия данных событий Player 9 для общего нативного дескриптора.
package
{
    import flash.display.MovieClip;
    import flash.events.IOErrorEvent;
    import flash.events.NetStatusEvent;
    import flash.events.ProgressEvent;
    import flash.events.TextEvent;


    // EN: Exercise older payload types without importing the new SWF 10 class.
    // RU: Проверить прежние типы данных без импорта нового класса SWF 10.
    public final class LegacyPayloadEventMovie extends MovieClip
    {
        // EN: Check scalar copy and shared object identity, plus inheritance.
        // RU: Проверить копирование скаляров, общую объектную ссылку и наследование.
        public function LegacyPayloadEventMovie()
        {
            super();
            stop();
            var progress:ProgressEvent = new ProgressEvent(ProgressEvent.PROGRESS, false, true, 16, 64);
            var copied:ProgressEvent = progress.clone() as ProgressEvent;
            copied.bytesLoaded = 32;
            trace("progress", progress.bytesLoaded, copied.bytesLoaded, copied.bytesTotal, copied.cancelable);

            var error:IOErrorEvent = new IOErrorEvent(IOErrorEvent.IO_ERROR, true, false, "not found");
            var text:TextEvent = error.clone() as TextEvent;
            trace("error", text is IOErrorEvent, text.type, text.text, text.bubbles);

            var info:Object = {code: "Net.Fixture"};
            var status:NetStatusEvent = new NetStatusEvent(NetStatusEvent.NET_STATUS, false, false, info);
            var duplicate:NetStatusEvent = status.clone() as NetStatusEvent;
            trace("status", duplicate !== status, duplicate.info === info, duplicate.info.code);
        }
    }
}
