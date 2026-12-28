// Copyright (c) 2026 bhgv
// EN: Read a standalone help article without opening a desktop or resolving URLs.
// RU: Читать отдельную статью без рабочего стола и открытия адресов.
package desktop {
    import flash.display.MovieClip;

    public final class MarkdownView extends MovieClip {
        private var page:HelpArticle; // EN/RU: Owns text and selection / хранит текст и выделение.

        // EN: Start with the packaged text. RU: Начать с вложенного текста.
        public function MarkdownView() {
            super();
            this.page = new HelpArticle(this.figure, this.follow);
            this.addChild(this.page);
            this.open(@DOCUMENT@);
            var prev:ToolbarButton = new ToolbarButton("<", 308);
            var next:ToolbarButton = new ToolbarButton(">", 308);
            next.x = 78;
            this.addChild(prev);
            this.addChild(next);
            prev.addEventListener("click", this.previousPage);
            next.addEventListener("click", this.nextPage);
        }

        // EN: Replace the whole article. RU: Заменить статью целиком.
        public function open(text:String):void {
            var article:* = this.page;
            article.show(text, "", false);
        }

        // EN: Resolve only the embedded illustration. RU: Разрешать только вложенный рисунок.
        private function figure(path:String):String {
            return path == @IMAGE@ ? @DRAWING@ : "";
        }

        // EN: Only local anchors are actionable. RU: Переход возможен только к местным якорям.
        private function follow(target:String):void {
            var article:* = this.page;
            if (target.charAt(0) == "#") {
                article.locate(target.substr(1));
            }
        }

        // EN/RU: Step back / Шаг назад.
        private function previousPage(event:*):void {
            var article:* = this.page;
            article.turn(-1);
        }

        // EN/RU: Step forward / Шаг вперёд.
        private function nextPage(event:*):void {
            var article:* = this.page;
            article.turn(1);
        }
    }
}
