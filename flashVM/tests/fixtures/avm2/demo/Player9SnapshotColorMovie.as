/* Copyright (c) 2026 bhgv
 * EN: Paint, recolor and clear a selection on live DefineText.
 * RU: Нарисовать, перекрасить и снять выделение текста DefineText.
 */
package demo
{
    import flash.display.MovieClip;
    import flash.external.ExternalInterface;
    import flash.text.StaticText;
    import flash.text.TextSnapshot;

    public final class Player9SnapshotColorMovie extends MovieClip
    {
        private var selection:TextSnapshot;

        /* EN: Schedule the selection after placement of the authored text.
         * RU: Выполнить выделение после размещения авторского текста. */
        public function Player9SnapshotColorMovie()
        {
            addFrameScript(0, prepare);
        }

        /* EN: Select just the second glyph and move the artwork after capture.
         * RU: Выделить второй глиф и переместить текст после получения снимка. */
        private function prepare():void
        {
            var text:StaticText = getChildAt(0) as StaticText;
            text.scaleX = text.scaleY = 4;
            selection = textSnapshot;
            selection.setSelectColor(0x28a75b);
            selection.setSelected(1, 2, true);
            text.x = 20;
            text.y = 20;
            trace("selection", selection.getSelectedText());
            if (ExternalInterface.available)
            {
                ExternalInterface.addCallback("recolor", recolor);
                ExternalInterface.addCallback("clearSelection", clearSelection);
            }
            stop();
        }

        /* EN: Recolor the existing selection. / RU: Перекрасить выделенный глиф. */
        private function recolor():void
        {
            selection.setSelectColor(0x8062ed);
        }

        /* EN: Remove the selection. / RU: Снять выделение. */
        private function clearSelection():void
        {
            selection.setSelected(1, 2, false);
        }
    }
}
