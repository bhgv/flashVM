/* Copyright (c) 2026 bhgv
 * EN: Observe a VFS PNG as a Bitmap, then replace it with an incomplete image.
 * RU: Проверить PNG из VFS как Bitmap, затем заменить его неполным изображением.
 */
package demo
{
    import flash.display.Bitmap;
    import flash.display.Loader;
    import flash.display.MovieClip;
    import flash.events.ErrorEvent;
    import flash.events.Event;
    import flash.events.IOErrorEvent;
    import flash.events.ProgressEvent;
    import flash.net.URLRequest;

    public class LoaderImageMovie extends MovieClip
    {
        private var loader:Loader;

        /* EN: Subscribe to the stable LoaderInfo before scheduling the image.
         * RU: Подписаться на постоянный LoaderInfo до постановки изображения в очередь. */
        public function LoaderImageMovie()
        {
            loader = new Loader();
            addChild(loader);
            loader.contentLoaderInfo.addEventListener(Event.OPEN, opened);
            loader.contentLoaderInfo.addEventListener(ProgressEvent.PROGRESS, progress);
            loader.contentLoaderInfo.addEventListener(Event.INIT, initialized);
            loader.contentLoaderInfo.addEventListener(Event.COMPLETE, complete);
            loader.contentLoaderInfo.addEventListener(Event.UNLOAD, unloaded);
            loader.contentLoaderInfo.addEventListener(IOErrorEvent.IO_ERROR, failed);
            loader.load(new URLRequest("pixels.png"));
        }

        /* EN: Verify that an open request has yet to publish its resource.
         * RU: Проверить, что открываемый запрос ещё не опубликовал ресурс. */
        private function opened(e:Event):void
        {
            trace("image|open|" + (loader.content === null));
        }

        /* EN: Verify delivery of the full encoded buffer from the VFS.
         * RU: Проверить доставку всего закодированного буфера из VFS. */
        private function progress(e:ProgressEvent):void
        {
            trace("image|progress|" + (e.bytesLoaded === e.bytesTotal && e.bytesTotal > 0));
        }

        /* EN: Check decoded RGBA values and the published display and metadata edges.
         * RU: Проверить RGBA и опубликованные связи сцены и метаданных. */
        private function initialized(e:Event):void
        {
            var image:Bitmap = loader.content as Bitmap;
            trace("image|init|" + image.bitmapData.width + "|" + image.bitmapData.height + "|"
                + (image.bitmapData.getPixel32(0, 0) === 0xffff0000) + "|"
                + (image.bitmapData.getPixel32(1, 0) === 0x8000ff00) + "|"
                + (image.parent === loader && image.loaderInfo === loader.contentLoaderInfo) + "|"
                + loader.contentLoaderInfo.contentType);
        }

        /* EN: Attempt a replacement after a successful complete.
         * RU: Попробовать заменить ресурс после успешного complete. */
        private function complete(e:Event):void
        {
            trace("image|complete");
            loader.load(new URLRequest("truncated.png"));
        }

        /* EN: Observe the cleared metadata and child before the replacement.
         * RU: Проверить сброшенные метаданные и потомка перед заменой. */
        private function unloaded(e:Event):void
        {
            trace("image|unload|" + (loader.content === null && loader.contentLoaderInfo.contentType === null));
        }

        /* EN: Check the real loader error through its ErrorEvent base and its clone.
         * RU: Проверить реальную ошибку загрузчика через базовый ErrorEvent и его копию. */
        private function failed(e:ErrorEvent):void
        {
            var copy:IOErrorEvent = e.clone() as IOErrorEvent;
            trace("image|error|" + (loader.content === null && loader.numChildren === 0 &&
                e is IOErrorEvent && copy !== null && copy.text === e.text && e.text.length > 0));
        }
    }
}
