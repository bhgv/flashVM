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


// EN: Filter an open chooser by the exact fixture basename, then choose its row.
// Save uses the basename field and must wait for the directory to load first.
// RU: Отфильтровать список по имени файла и выбрать строку. Перед вводом имени
// для сохранения дождаться загрузки каталога.
function movieTestFile(name) {
    var dialog = desktopFileDialog;
    var ready = !!dialog * (!dialog.save + !dialog.loading);
    if (ready) {
        var typed = _root.handleDesktopFileKey(4, 0, 0, name, false);
        var chosen = _root.handleDesktopFileKey(1, 13, 1, "", false);
    }
    return !!ready;
}


// EN: Finish dialog work separately from dispatching edits to the document.
// RU: Завершить действия файлового диалога отдельно от отправки правок документа.
function movieTestExportDialog(step) {
    var dialog = desktopFileDialog;
    if (dialog.save * !dialog.loading) {
        if (!(step - 14) + !(step - 19)) {
            var name = "card.swf";
            if (!(step - 14) * movieTestReopen) {
                name = "card-reopened.swf";
            }
            var accepted = _root.movieTestFile(name);
            if (accepted) {
                movieTestStep = 15;
                if (!(step - 19)) {
                    movieTestStep = 20;
                }
            }
        }
        if (!(step - 20) * !dialog.status.indexOf("Choose an unused filename.")) {
            var cancelled = _root.handleDesktopFileKey(1, 27, 1, "", false);
            movieTestStep = 16;
        }
    }
}


// EN: Observe only acknowledged revisions and leave real UI event dispatch intact.
// RU: Наблюдать подтверждённые ревизии, сохраняя штатную обработку событий.
onTerminalEvent = function() {
    var delay = _root.movieTestTerminal();
    var editor = desktopSVG[1];
    if (desktopFileDialog) {
        var file = _root.movieTestExportDialog(movieTestStep);
    }
    if (!desktopFileDialog * desktopReady * !!editor.frame * !editor.closed * !editor.pending * !editor.queue.length) {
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
