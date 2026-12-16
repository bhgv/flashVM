// Copyright (c) 2026 bhgv
// EN: Load the worker's movie below an independently unloadable parent.
// RU: Загрузить фильм задачи под родителем с независимой выгрузкой.
package demo
{
    import flash.display.Loader;
    import flash.display.MovieClip;
    import flash.net.URLRequest;

    public class WorkerLifetimeBranch extends MovieClip
    {
        public var nested:Loader; // EN: Nested movie's loader. / RU: Загрузчик вложенного фильма.

        // EN: Start a nested VFS request in this movie's domain.
        // RU: Начать вложенный запрос VFS в домене этого фильма.
        public function WorkerLifetimeBranch()
        {
            nested = new Loader();
            addChild(nested);
            nested.load(new URLRequest("worker-derived.swf"));
        }
    }
}
