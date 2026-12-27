// Copyright (c) 2026 bhgv
// EN: Source movie checks the actual player's host declaration before first frame.
// RU: Ролик из исходника проверяет декларацию настоящего плеера до первого кадра.
package
{
    import flash.display.MovieClip;
    import flash.ui.Mouse;
    import flash.ui.MouseCursor;

    public final class CursorHostMovie extends MovieClip
    {
        // EN: The test builds true (X11) and false (dummy) in separate directories.
        // RU: Тест собирает true (X11) и false (dummy) в отдельных каталогах.
        private static const EXPECTED_PERSISTENT:Boolean = true;

        public function CursorHostMovie()
        {
            super();
            stop();
            if (Mouse.supportsCursor != EXPECTED_PERSISTENT || Mouse.supportsNativeCursor)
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
        }
    }
}
