// Copyright (c) 2026 bhgv
// EN: Verify static initialization and native timeline access from a SWF 9 document.
// RU: Проверить статическую инициализацию и доступ к таймлайну из документа SWF 9.
package demo {
    import flash.display.MovieClip;

    public final class Main extends MovieClip {
        trace("class initialized");

        // EN: Initialize the timeline and report a native transform and frame.
        // RU: Инициализировать шкалу и вывести координату и кадр.
        public function Main() {
            super();
            x = 7;
            trace("document ready", currentFrame, x);
        }
    }
}
