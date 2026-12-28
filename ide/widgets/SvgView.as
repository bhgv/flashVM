// Copyright (c) 2026 bhgv
// EN: Display the same projected SVG rows as the IDE help system.
// RU: Показать ту же проекцию SVG, что и в справке IDE.
package desktop {
    import flash.display.MovieClip;

    public final class SvgView extends MovieClip {
        private var picture:TutorialPicture; // EN/RU: Owned vector surface / собственный холст.

        // EN: Use the bundled drawing. RU: Показать вложенную схему.
        public function SvgView() {
            super();
            this.picture = new TutorialPicture();
            this.addChild(this.picture);
            this.show(@DRAWING@);
        }

        // EN: Return the displayed height. RU: Вернуть высоту показанной схемы.
        public function show(rows:String):Number {
            var drawing:* = this.picture;
            return drawing.show(rows, 580, 340);
        }
    }
}
