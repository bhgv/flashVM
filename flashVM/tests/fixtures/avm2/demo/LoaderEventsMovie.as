/* Copyright (c) 2026 bhgv
 * EN: Observe a Loader child entering and leaving the display tree.
 * RU: Наблюдать появление и удаление загруженного потомка.
 */
package demo
{
    import flash.display.Loader;
    import flash.display.MovieClip;
    import flash.events.Event;
    import flash.net.URLRequest;

    public class LoaderEventsMovie extends MovieClip
    {
        private var loader:Loader;

        public function LoaderEventsMovie()
        {
            loader = new Loader();
            addChild(loader);
            loader.addEventListener(Event.ADDED, attached);
            loader.addEventListener(Event.REMOVED, removed);
            loader.contentLoaderInfo.addEventListener(Event.INIT, initialized);
            loader.contentLoaderInfo.addEventListener(Event.UNLOAD, unloaded);
            loader.load(new URLRequest("fixture.swf"));
        }

        private function attached(e:Event):void
        {
            trace("loader-added|" + (e.target === loader.content && loader.content.stage === stage));
        }

        private function initialized(e:Event):void
        {
            loader.content.addEventListener(Event.REMOVED_FROM_STAGE, leaving);
            trace("loader-init|" + loader.numChildren);
            loader.unload();
        }

        private function removed(e:Event):void
        {
            trace("loader-removed|" + (e.target === loader.content && loader.content.parent === loader));
        }

        private function leaving(e:Event):void
        {
            trace("loader-stage|" + (e.target === loader.content && loader.content.stage === stage));
        }

        private function unloaded(e:Event):void
        {
            trace("loader-unload|" + (loader.content === null && loader.numChildren === 0));
        }
    }
}
