// Copyright (c) 2026 bhgv
// EN: Exercise line breakpoint commands from the shaped debugger gutter.
// RU: Проверить команды точек по строкам размеченного поля отладчика.


// EN: Click line six in the rendered debugger gutter.
// RU: Нажать на шестую строку в видимом поле точек.
pairedMovieDebugPoint = function(editor, guest, draft) {
    if (movieDebugTestPhase == 2 && draft.frame && draft.pane.breakpointMarks.text.indexOf("▶") >= 0) {
        if (_root.pairedMovieGutter(draft, 6)) {
            movieDebugTestPhase = 201;
        }
    }
    if (movieDebugTestPhase == 201 && guest.debugPointAck && !guest.debugPointStatus &&
        draft.pane.breakpointMarks.text.indexOf("●") >= 0) {
        var opened = _root.openDesktopDebugCondition(draft, 6);
        var typed = _root.handleDesktopDebugConditionKey(4, 0, 0, "value > 5 && value < 7", false);
        var submitted = _root.handleDesktopDebugConditionKey(1, 13, 1, "", false);
        movieDebugTestPhase = 3;
    }
    if (movieDebugTestPhase == 3 && guest.debugPointAck && !guest.debugPointStatus &&
        draft.pane.breakpointMarks.text.indexOf("◆") >= 0) {
        trace("PASS movie debugger accepted a line from the source pane");
        var resumed = _root.pairedMovieToolbar(editor, 11);
        movieDebugTestPhase = 4;
    }
};
