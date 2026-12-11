// Copyright (c) 2026 bhgv
// EN: Exercise system clipboard paste, copy, empty paste and cut with real SDL input.
// RU: Проверить системную вставку, копирование, пустую вставку и вырезание через SDL.

clipboardPhase = 0; // Observer stage.
clipboardDeadline = getTimer() + 15000; // Bound the entire desktop test.
clipboardExpected = "outside Ж\nline"; // UTF-8 input after editor newline normalization.
clipboardEmptySequence = 0; // Editor command count before empty paste.


// EN: Wait for an editor, then drive the host clipboard probe through trace markers.
// RU: Дождаться редактора, затем управлять проверкой через метки в trace.
pollSystemClipboard = function() {
    var editor = desktopEditors[desktopEditorActive];
    if (desktopReady && !desktopOpen && !desktopOutgoing) {
        if (clipboardPhase == 0) {
            clipboardPhase = 1;
            var opened = desktopChromeCommands.push([1, 28, ""]);
        }
        if (clipboardPhase == 1 && editor.frame && editor.language == "limbo" && !editor.pending) {
            clipboardPhase = 2;
            var dismissed = _root.dismissDesktopWelcome();
            trace("IDE_CLIP_PASTE");
        }
        if (clipboardPhase == 2 && editor.frame[2] == clipboardExpected && !editor.pending) {
            clipboardPhase = 3;
            trace("IDE_CLIP_COPY");
        }
        if (clipboardPhase == 3 && desktopClipboardRevision == 1 && !editor.pending) {
            clipboardPhase = 4;
            clipboardEmptySequence = editor.sequence;
            trace("IDE_CLIP_EMPTY");
        }
        if (clipboardPhase == 4 && editor.sequence > clipboardEmptySequence && !editor.pending &&
            editor.frame[2] == clipboardExpected) {
            clipboardPhase = 5;
            trace("IDE_CLIP_CUT");
        }
        if (clipboardPhase == 5 && desktopClipboardRevision == 2 && editor.frame[2] == "" && !editor.pending) {
            clipboardPhase = 6;
            trace("PASS paired editor exchanged text with SDL clipboard");
        }
        if (getTimer() > clipboardDeadline && clipboardPhase < 6) {
            trace("FAIL system clipboard phase " + clipboardPhase + " seq " + editor.sequence + " text " + editor.frame[2]);
            clipboardPhase = 6;
        }
        if (clipboardPhase == 6) {
            var quit = desktopChromeCommands.push([1, 7, ""]);
            clipboardPhase = 7;
        }
    }
    if (clipboardPhase != 7) {
        var next = setTimeout(_root.pollSystemClipboard, 30);
    }
};
var systemClipboardTimer = setTimeout(_root.pollSystemClipboard, 30); // First desktop poll.
