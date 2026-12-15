/* Copyright (c) 2026 bhgv
 * EN: Observe a streamed image and then a truncated replacement.
 * RU: Проверить потоковое изображение, затем усечённый ресурс при замене.
 */
package demo
{
    import flash.display.Bitmap;
    import flash.display.Loader;
    import flash.display.MovieClip;
    import flash.events.Event;
    import flash.events.IOErrorEvent;
    import flash.events.ProgressEvent;
    import flash.net.URLRequest;

    public class LoaderCodecMovie extends MovieClip
    {
        private var loader:Loader; // One Loader kept through success and replacement.

        /* EN: Bind observers and request an image from the test mount.
         * RU: Зарегистрировать обработчики и запросить изображение из тестового VFS. */
        public function LoaderCodecMovie()
        {
            loader = new Loader();
            addChild(loader);
            loader.contentLoaderInfo.addEventListener(Event.OPEN, opened);
            loader.contentLoaderInfo.addEventListener(ProgressEvent.PROGRESS, progress);
            loader.contentLoaderInfo.addEventListener(Event.INIT, initialized);
            loader.contentLoaderInfo.addEventListener(Event.COMPLETE, complete);
            loader.contentLoaderInfo.addEventListener(Event.UNLOAD, unloaded);
            loader.contentLoaderInfo.addEventListener(IOErrorEvent.IO_ERROR, failed);
            loader.load(new URLRequest("pixels"));
        }

        /* EN: Trace the initial state for either request. RU: Записать состояние при открытии. */
        private function opened(e:Event):void
        {
            trace("open|" + (loader.content === null));
        }

        /* EN: Trace encoded progress while the bitmap is still private.
         * RU: Записать прогресс входного потока, пока Bitmap скрыт. */
        private function progress(e:ProgressEvent):void
        {
            trace("progress|" + e.bytesLoaded + "|" + e.bytesTotal + "|" + (loader.content === null));
        }

        /* EN: Observe dimensions, decoded pixels and document-owned metadata.
         * RU: Проверить размеры, пиксели и метаданные документа. */
        private function initialized(e:Event):void
        {
            var image:Bitmap = loader.content as Bitmap;
            trace("init|" + image.bitmapData.width + "|" + image.bitmapData.height + "|"
                + image.bitmapData.getPixel32(0, 0) + "|" + image.bitmapData.getPixel32(1, 0) + "|"
                + image.bitmapData.getPixel32(0, 1) + "|" + image.loaderInfo.contentType);
        }

        /* EN: Replace successful content with a truncated resource.
         * RU: Заменить успешно загруженное содержимое усечённым ресурсом. */
        private function complete(e:Event):void
        {
            trace("complete");
            loader.load(new URLRequest("broken"));
        }

        /* EN: Verify that the previous content has been cleared.
         * RU: Проверить удаление предыдущего содержимого. */
        private function unloaded(e:Event):void
        {
            trace("unload|" + (loader.content === null));
        }

        /* EN: Observe a terminal decode failure without a replacement child.
         * RU: Проверить ошибку декодирования без публикации нового потомка. */
        private function failed(e:IOErrorEvent):void
        {
            trace("error|" + (loader.content === null && loader.numChildren === 0));
        }
    }
}
