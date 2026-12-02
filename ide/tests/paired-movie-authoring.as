// Copyright (c) 2026 bhgv
// EN: Observe a complete authored movie in the running paired IDE.
// RU: Наблюдать создание готового ролика в работающей парной IDE.

movieTestTerminal = onTerminalEvent; // EN/RU: Production dispatcher / штатный обработчик.
movieTestStep = 0;                   // EN/RU: Acknowledged edit step / подтверждённый шаг.
movieTestReopen = false;             // EN/RU: True for saved input / признак сохранённого входа.


// EN: Commit pasted text via the normal editor field and its Enter action.
// RU: Вставить текст через штатное поле редактора и подтвердить Enter.
function movieTestText(editor, text) {
    var typed = _root.handleDesktopSVGIdKey(editor, 4, 0, 0, text, false);
    var applied = _root.handleDesktopSVGIdKey(editor, 1, 13, 1, "", false);
}


// EN: Observe only acknowledged revisions and leave real UI event dispatch intact.
// RU: Наблюдать подтверждённые ревизии, сохраняя штатную обработку событий.
onTerminalEvent = function() {
    var delay = _root.movieTestTerminal();
    var editor = desktopSVG[1];
    if (desktopReady * !!editor.frame * !editor.closed * !editor.pending * !editor.queue.length) {
        var step = movieTestStep;
        var view = editor.frame[9];
        var card = _root.findSVGObject(1, "card");
        var art = _root.movieTestArtwork(editor, step, view, card);
        var wired = _root.movieTestButton(editor, step, view, card);
        var tested = _root.movieTestPreview(editor, step, view, card);
        if (!(step - 16) * !desktopOutgoing) {
            desktopOutgoing = "fvd1:000000010000000100010003000000000000000000000000";
            movieTestStep = 17;
            delay = 0;
        }
        if ((movieTestStep - step) * !!desktopOutgoing) {
            delay = 0;
        }
    }
    return delay;
};
