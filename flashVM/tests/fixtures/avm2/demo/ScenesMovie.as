// Copyright (c) 2026 bhgv
// EN: Check typed scene snapshots, frame addresses and deferred navigation.
// RU: Проверить типы снимков сцен, адреса кадров и отложенные переходы.
package demo
{
    import flash.display.FrameLabel;
    import flash.display.MovieClip;
    import flash.display.Scene;

    public final class ScenesMovie extends MovieClip
    {
        private var visited:Boolean; // EN/RU: Skips repeated setup / Пропуск повторной настройки.
        private var moved:Boolean;   // EN/RU: Checks a second visit to the scene / Проверка второго входа в сцену.


        // EN: Install scripts addressed in the full timeline.
        // RU: Установить скрипты с абсолютными индексами шкалы.
        public function ScenesMovie()
        {
            stop();
            addFrameScript(0, first, 129, intro, 130, middle, 131, ending);
        }


        // EN: Inspect independent scene snapshots and enter the second scene by its name.
        // RU: Проверить независимые снимки и войти во вторую сцену по имени.
        private function first():void
        {
            stop();
            if (visited)
            {
                trace("back", currentScene.name, currentFrame, currentLabel);
                return;
            }
            visited = true;
            var all:Array = scenes;
            var left:Scene = all[0];
            var right:Scene = all[1];
            var synthetic:FrameLabel = new FrameLabel("local", 4);
            trace("scenes", all.length, left.name, left.numFrames, right.name, right.numFrames,
                totalFrames, framesLoaded, synthetic.name, synthetic.frame);
            var saved:Array = right.labels;
            for (var i:int = 0; i < saved.length; ++i)
            {
                var label:FrameLabel = saved[i];
                trace("label", label.frame, label.name);
            }
            saved.splice(0, saved.length);
            trace("snapshot", right.labels.length, scenes[1].labels.length, currentLabels.length,
                currentFrame, currentLabel, this["currentFrameLabel"]);
            var seek:Function = gotoAndStop;
            seek(2, "Outro");
        }


        // EN: Observe the relative frame number before and after the nextScene call.
        // RU: Проверить относительный номер кадра до и после nextScene.
        private function intro():void
        {
            trace("intro", currentFrame, currentScene.name, currentLabel);
            if (moved)
            {
                prevScene();
            }
            else
            {
                moved = true;
                nextScene();
            }
        }


        // EN: Reject a missing scene, then seek through the ordinary FrameLabel tag.
        // RU: Отклонить неизвестную сцену, затем перейти по обычному тегу FrameLabel.
        private function middle():void
        {
            trace("middle", currentFrame, currentScene.name, currentLabel, this["currentFrameLabel"]);
            try
            {
                gotoAndStop("opening", "Missing");
            }
            catch (error:ArgumentError)
            {
                trace("missing", error.errorID);
            }
            gotoAndStop("last", "Outro");
        }


        // EN: Resolve an omitted scene relative to the selected scene.
        // RU: Разрешить адрес без сцены относительно выбранной сцены.
        private function ending():void
        {
            trace("ending", currentFrame, currentLabel, this["currentFrameLabel"]);
            gotoAndStop(1);
        }
    }
}
