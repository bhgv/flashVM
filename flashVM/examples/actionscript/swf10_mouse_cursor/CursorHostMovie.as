// Copyright (c) 2026 bhgv
// EN: Source movie checks the actual player's host declaration before first frame.
// RU: Ролик из исходника проверяет декларацию настоящего плеера до первого кадра.
package
{
    import flash.display.MovieClip;
    import flash.ui.Mouse;
    import flash.ui.MouseCursor;
    import flash.ui.MouseCursorData;
    import flash.display.BitmapData;

    public final class CursorHostMovie extends MovieClip
    {
        // EN: The test builds true (X11) and false (dummy) in separate directories.
        // RU: Тест собирает true (X11) и false (dummy) в отдельных каталогах.
        private static const EXPECTED_PERSISTENT:Boolean = true;

        public function CursorHostMovie()
        {
            super();
            stop();
            if (Mouse.supportsCursor != EXPECTED_PERSISTENT || Mouse.supportsNativeCursor != EXPECTED_PERSISTENT)
            {
                throw new Error("host cursor capability mismatch");
            }
            Mouse.cursor = MouseCursor.HAND;
            Mouse.hide();
            Mouse.cursor = MouseCursor.IBEAM;
            if (Mouse.cursor != MouseCursor.IBEAM)
            {
                throw new Error("host cursor request mismatch");
            }
            Mouse.show();
            // EN: Build a color cursor from source pixels, including on a headless host.
            // RU: Собрать цветной курсор из исходных пикселей, в том числе без окна.
            var data:MouseCursorData = new MouseCursorData();
            var frames:Vector.<BitmapData> = new Vector.<BitmapData>(2);
            frames[0] = new BitmapData(2, 2, true, 0xff228844);
            frames[1] = new BitmapData(2, 2, true, 0x88882244);
            data.data = frames;
            data.frameRate = 12.5;
            Mouse.registerCursor("host example", data);
            Mouse.cursor = "host example";
            if (Mouse.cursor != "host example")
            {
                throw new Error("host custom cursor mismatch");
            }
        }
    }
}
