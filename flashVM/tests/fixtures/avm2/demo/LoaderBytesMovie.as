/* Copyright (c) 2026 bhgv
 * EN: Exercise successful, cancelled and invalid loads without a VFS reader.
 * RU: Проверить успешные, отменённые и ошибочные загрузки без читателя VFS.
 */
package demo
{
    import flash.display.Bitmap;
    import flash.display.Loader;
    import flash.display.Sprite;
    import flash.events.Event;
    import flash.events.IOErrorEvent;
    import flash.events.ProgressEvent;
    import flash.system.ApplicationDomain;
    import flash.system.LoaderContext;
    import flash.utils.ByteArray;

    public class LoaderBytesMovie extends Sprite
    {
        private var loader:Loader = new Loader();
        private var phase:String = "swf";
        private var length:uint;

        public function LoaderBytesMovie()
        {
            var cancelled:Loader = new Loader();
            cancelled.contentLoaderInfo.addEventListener(Event.OPEN, unexpected);
            cancelled.loadBytes(bytes(LoaderBytesData.swf));
            cancelled.close();
            loader.contentLoaderInfo.addEventListener(Event.OPEN, opened);
            loader.contentLoaderInfo.addEventListener(ProgressEvent.PROGRESS, progress);
            loader.contentLoaderInfo.addEventListener(Event.INIT, initialized);
            loader.contentLoaderInfo.addEventListener(Event.COMPLETE, completed);
            loader.contentLoaderInfo.addEventListener(Event.UNLOAD, unloaded);
            loader.contentLoaderInfo.addEventListener(IOErrorEvent.IO_ERROR, failed);
            try
            {
                loader.loadBytes(new ByteArray());
            }
            catch (e:ArgumentError)
            {
                trace("empty rejected");
            }
            submit(LoaderBytesData.swf);
            trace("queued|" + (loader.content === null));
        }

        private function unexpected(e:Event):void
        {
            trace("unexpected open");
        }

        private function bytes(hex:String):ByteArray
        {
            var out:ByteArray = new ByteArray();
            for (var i:int = 0; i < hex.length; i += 2)
            {
                var high:int = hex.charCodeAt(i);
                var low:int = hex.charCodeAt(i + 1);
                out.writeByte((high < 97 ? high - 48 : high - 87) * 16 + (low < 97 ? low - 48 : low - 87));
            }
            return out;
        }

        private function submit(hex:String):void
        {
            var buffer:ByteArray = bytes(hex);
            length = buffer.length;
            loader.loadBytes(buffer, new LoaderContext());
            var cursor:Boolean = buffer.position == length;
            buffer.length = 1;
            buffer[0] = 0;
            trace(phase + "|snapshot|" + cursor);
        }

        private function opened(e:Event):void
        {
            trace(phase + "|open|" + (loader.content === null && loader.contentLoaderInfo.url === null));
        }

        private function progress(e:ProgressEvent):void
        {
            trace(phase + "|progress|" + (e.bytesLoaded == length && e.bytesTotal == length &&
                loader.contentLoaderInfo.bytesTotal == length));
        }

        private function initialized(e:Event):void
        {
            var good:Boolean = loader.content.loaderInfo === loader.contentLoaderInfo && loader.numChildren == 1;
            var source:ByteArray = loader.contentLoaderInfo.bytes;
            var expected:ByteArray = bytes(phase == "png" ? LoaderBytesData.png : LoaderBytesData.swf);
            good = good && source.position == 0 && source.length == expected.length;
            for (var i:int = 0; i < expected.length && good; ++i)
            {
                good = source[i] == expected[i];
            }
            if (phase == "png")
            {
                var image:Bitmap = loader.content as Bitmap;
                good = good && image.bitmapData.width == 2 && image.bitmapData.height == 1 &&
                    image.bitmapData.getPixel32(1, 0) == 0x800000ff && loader.contentLoaderInfo.contentType == "image/png";
            }
            else
            {
                var domain:ApplicationDomain = loader.contentLoaderInfo.applicationDomain;
                good = good && loader.contentLoaderInfo.contentType == "application/x-shockwave-flash" &&
                    domain !== null && domain.parentDomain === ApplicationDomain.currentDomain;
            }
            trace(phase + "|init|" + good);
        }

        private function completed(e:Event):void
        {
            trace(phase + "|complete");
            if (phase == "swf")
            {
                phase = "bad";
                submit("465753");
            }
            else
            {
                loader.unload();
            }
        }

        private function unloaded(e:Event):void
        {
            trace("unload|" + (loader.content === null && loader.numChildren == 0));
        }

        private function failed(e:IOErrorEvent):void
        {
            trace(phase + "|error|" + (loader.content === null && loader.numChildren == 0));
            if (phase == "bad")
            {
                phase = "png";
                submit(LoaderBytesData.png);
            }
        }
    }
}
