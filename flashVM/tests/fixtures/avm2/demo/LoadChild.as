// Copyright (c) 2026 bhgv
// EN: Request a further clip relative to this movie's own directory.
// RU: Запросить следующий клип относительно каталога этого фильма.
package demo
{
    import flash.display.Loader;
    import flash.display.MovieClip;
    import flash.events.Event;
    import flash.net.URLRequest;

    public class LoadChild extends MovieClip
    {
        // EN: Initialize before init and enqueue one nested load.
        // RU: Инициализировать до init и поставить в очередь одну вложенную загрузку.
        public function LoadChild()
        {
            x = 17;
            trace("child constructor");
            var child:Loader = new Loader();
            child.contentLoaderInfo.addEventListener(Event.COMPLETE, ready);
            addChild(child);
            child.load(new URLRequest("leaf.swf"));
        }


        // EN: Report only when a nested load actually completes.
        // RU: Сообщить только при фактическом завершении вложенной загрузки.
        private function ready(event:Event):void
        {
            trace("nested ready", event.target.url);
        }
    }
}
