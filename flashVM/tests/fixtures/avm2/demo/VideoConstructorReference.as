// Copyright (c) 2026 bhgv
// EN: Replay version-independent cases from the external Video constructor trace as SWF 9.
// RU: Повторить не зависящие от версии случаи внешней трассы конструктора Video в SWF 9.
package
{
    import flash.display.MovieClip;
    import flash.media.Video;

    public class VideoConstructorReference extends MovieClip
    {
        // EN: Exercise constructor defaults, coercion, and negative dimensions.
        // RU: Проверить размеры по умолчанию, приведение типов и отрицательные размеры.
        public function VideoConstructorReference()
        {
            report("new Video()", new Video());
            check("new Video(undefined)", undefined);
            check("new Video(null)", null);
            check("new Video(undefined, 100)", undefined, 100);
            check("new Video(100, null)", 100, null);
            report("new Video(1)", new Video(1));
            check("new Video(0, 100)", 0, 100);
            check("new Video(100, 0)", 100, 0);
            check("new Video(800, 600)", 800, 600);
            check("new Video(-1)", -1);
            check("new Video(100, -1)", 100, -1);
            check("new Video(0, -1)", 0, -1);
            check("new Video(-1, 0)", -1, 0);
            check("new Video(0.5)", 0.5);
            check("new Video(1.9)", 1.9);
            check("new Video(-0.5)", -0.5);
            check("new Video(-1.5)", -1.5);
            check("new Video(NaN)", NaN);
            check("new Video(100, Infinity)", 100, Infinity);
            check("new Video(2880, 2880)", 2880, 2880);
        }


        // EN: Let the VM coerce untyped extents and report the ID of a caught RangeError.
        // RU: Поручить VM приведение размеров и вывести ID перехваченной RangeError.
        private function check(label:String, width:*, height:* = 240):void
        {
            var video:Class = Video;
            try
            {
                report(label, new video(width, height));
            }
            catch (error:RangeError)
            {
                trace(label + " -> THROWS #" + error.errorID);
            }
        }


        // EN: Emit the original trace format for whole-number dimensions and scales.
        // RU: Вывести исходный формат трассы для целых размеров и масштабов.
        private function report(label:String, video:Video):void
        {
            trace(label + " -> w=" + video.width + ".00 h=" + video.height + ".00 sx=" +
                video.scaleX + ".00 sy=" + video.scaleY + ".00 vW=" + video.videoWidth +
                ".00 vH=" + video.videoHeight + ".00");
        }
    }
}
