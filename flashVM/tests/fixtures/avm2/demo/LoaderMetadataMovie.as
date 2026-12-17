// Copyright (c) 2026 bhgv
// EN: Read intrinsic LoaderInfo metadata before and after each load.
// RU: Прочитать исходные метаданные LoaderInfo до и после загрузок.
package demo
{
    import flash.display.Loader;
    import flash.display.LoaderInfo;
    import flash.display.MovieClip;
    import flash.events.Event;
    import flash.events.IOErrorEvent;
    import flash.utils.ByteArray;

    public class LoaderMetadataMovie extends MovieClip
    {
        private var loader:Loader; // One Loader is reused for different content formats.
        private var phase:String; // Label for each input prepared by the fixture builder.

        // EN: Observe a fresh LoaderInfo, then load the embedded SWF.
        // RU: Проверить новый LoaderInfo, затем загрузить встроенный SWF.
        public function LoaderMetadataMovie()
        {
            loader = new Loader();
            var info:LoaderInfo = loader.contentLoaderInfo;
            trace("owner", info.loader === loader, info === loader.contentLoaderInfo, loader.content === null);
            try
            {
                trace("initial", loader.contentLoaderInfo.width);
            }
            catch (error:Error)
            {
                trace("initial error", error.errorID);
            }
            loader.contentLoaderInfo.addEventListener(Event.INIT, initialized);
            loader.contentLoaderInfo.addEventListener(Event.COMPLETE, completed);
            loader.contentLoaderInfo.addEventListener(IOErrorEvent.IO_ERROR, failed);
            phase = "swf";
            submit(LoaderBytesData.swf);
        }

        // EN: Decode the fixture's hex bytes and pass them to the normal deferred loader.
        // RU: Декодировать байты из шестнадцатеричной строки и передать штатному Loader.
        private function submit(hex:String):void
        {
            var data:ByteArray = new ByteArray();
            for (var i:int = 0; i < hex.length; i += 2)
            {
                var high:int = hex.charCodeAt(i);
                var low:int = hex.charCodeAt(i + 1);
                data.writeByte((high < 97 ? high - 48 : high - 87) * 16 + (low < 97 ? low - 48 : low - 87));
            }
            loader.loadBytes(data);
        }

        // EN: Read header or pixel metadata and check that display transforms leave it unchanged.
        // RU: Прочитать заголовок или размеры растра и проверить независимость от преобразований.
        private function initialized(event:Event):void
        {
            var info:LoaderInfo = loader.contentLoaderInfo;
            trace(phase, info.width, info.height);
            trace("content", info.loader === loader, info.content === loader.content,
                info.content.loaderInfo === info);
            report(info, "frameRate");
            report(info, "swfVersion");
            report(info, "actionScriptVersion");
            if (phase == "swf")
            {
                info.content.scaleX = 2;
                info.content.scaleY = 3;
                trace("scale", info.content.scaleX, info.content.scaleY);
            }
            trace("intrinsic", info.width, info.height);
        }

        // EN: Look up a SWF-only property without losing later checks when Adobe raises an error.
        // RU: Прочитать свойство SWF и продолжить проверку после возможной ошибки Adobe.
        private function report(info:LoaderInfo, property:String):void
        {
            try
            {
                trace(property, info[property]);
            }
            catch (error:Error)
            {
                trace(property, error.errorID);
            }
        }

        // EN: Replace the successful SWF with a PNG and stop after the image is published.
        // RU: Заменить успешно загруженный SWF на PNG и остановиться после публикации растра.
        private function completed(event:Event):void
        {
            if (phase == "swf")
            {
                phase = "png";
                submit(LoaderBytesData.png);
            }
            else
            {
                stop();
            }
        }

        // EN: Record the codec-free profile's normal image load failure.
        // RU: Зафиксировать штатный отказ при загрузке растра в профиле без кодеков.
        private function failed(event:IOErrorEvent):void
        {
            trace(phase, "unavailable");
            stop();
        }
    }
}
