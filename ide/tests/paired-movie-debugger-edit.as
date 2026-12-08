// Copyright (c) 2026 bhgv
// EN: Exercise the source editor, rebuild and retained Watch through real stopped movies.
// RU: Проверить редактор исходника, пересборку и сохранение Watch на остановках ролика.


// EN: Open a draft through the line context menu and apply a new first line.
// RU: Открыть черновик через меню строки и применить новую первую строку.
pairedMovieEditSource = function(editor, guest, draft) {
    var state = editor.debugEditTest;
    if (movieDebugTestPhase == 30 && draft.frame) {
        var placed = _root.centerDesktopSourceLine(draft, 1);
        editor.debugEditTest = [editor.movieSourceGroup, editor.movieWatch, draft, guest];
        movieDebugTestPhase = 31;
    }
    if (movieDebugTestPhase == 31 && draft.frame && !draft.pending && !draft.queue.length) {
        var point = _root.pairedMovieWordPoint(draft, 2);
        if (point) {
            var menu = _root.pressDesktopDebugWord(draft, true, point.x, point.y);
            var context = desktopDebugSourceMenu;
            if (menu && context.line == 1) {
                var choice = _root.chooseDesktopDebugSourceMenu(context, 3);
                movieDebugTestPhase = 32;
            }
        }
    }
    if (movieDebugTestPhase == 32) {
        var edit = state[2].tab.edit;
        if (edit.frame && !edit.pending && !edit.queue.length && edit.pane.buttons) {
            if (edit.frame[5][4] == 0 && edit.language == "as2" && desktopClipFocus == edit && edit.pane.codeShelf) {
                if (_root.pairedMovieResizeShelf(edit)) {
                    trace("PASS source editor shelf resized");
                }
                var inserted = _root.queueDesktopEditorJob(edit, ["key", 0, false, false, "trace(\"REBUILT\");\n"], false);
                var applied = _root.pressDesktopClipButton(edit, 1);
                movieDebugTestPhase = 33;
            }
        }
    }
    if (movieDebugTestPhase == 33 && editor.movieDebugDirty && guest == state[3] && !editor.movieRestart) {
        var restarted = _root.controlDesktopMovieDebug(editor, 2);
        movieDebugTestPhase = 34;
    }
};


// EN: Require both windows and original Watch state to survive a new VM and shifted breakpoint.
// RU: Проверить оба окна и прежний Watch после замены VM и сдвига точки останова.
pairedMovieCheckRebuild = function(editor, guest, draft) {
    var state = editor.debugEditTest;
    var watch = editor.movieWatch;
    if (movieDebugTestPhase == 34 && guest != state[3] && guest.debugStop == 1 &&
        !editor.movieDebugDirty && draft.frame && draft.debugText.indexOf("trace(\"REBUILT\");") == 0) {
        var markers = _root.desktopMoviePointLines(draft);
        if (watch == state[1] && editor.movieSourceGroup == state[0] && draft == state[2] &&
            !draft.tab.edit.closed && watch.pinned.length && markers.l7 == 3) {
            var resumed = _root.controlDesktopMovieDebug(editor, 2);
            movieDebugTestPhase = 35;
        }
    }
    if (movieDebugTestPhase == 35 && guest.debugLine == 7 && guest.debugStop == 2 &&
        guest.output.indexOf("REBUILT") >= 0) {
        trace("PASS editable source rebuilt the movie with retained Watch, tabs and shifted breakpoints");
        var resumed = _root.controlDesktopMovieDebug(editor, 2);
        movieDebugTestPhase = 36;
    }
    if (movieDebugTestPhase == 36 && guest.debugStop == 3 && guest.debugUnit == state[2].debugUnit + 1) {
        var resumed = _root.controlDesktopMovieDebug(editor, 2);
        movieDebugTestPhase = 10;
    }
};


// EN: Show the workspace request and editor state when the acceptance poll times out.
// RU: Показать запрос рабочей области и редактор при таймауте проверки.
pairedMovieWorkspaceStatus = function() {
    var editor = desktopEditors[desktopEditorActive];
    return " | attached " + editor.attachedEdit.status + " | editor " + editor.path +
        " at " + editor.frame[5][4] + " | jump " + desktopDebugWorkspaceJump +
        " | chrome " + desktopChromeCommands.length;
};
