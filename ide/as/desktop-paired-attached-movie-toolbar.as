// Copyright (c) 2026 bhgv
// EN: Route preview toolbar clicks through the attached debugger session.
// RU: Направлять кнопки предпросмотра в подключённую отладочную сессию.

desktopAttachedMovieKeyNote = false; // Floating note explicitly chosen for shortcut input.


// EN: Map a painted button depth to the corresponding existing Debug palette action.
// RU: Сопоставить глубину нарисованной кнопки с действующей командой палитры Debug.
controlDesktopAttachedMovie = function(hit) {
    var actions = [39, 40, 41, 42, 53];
    var queued = desktopChromeCommands.push([1, actions[hit - 10], ""]);
};


// EN: Remember the selected attached preview note, or release its shortcut focus.
// RU: Запомнить выбранное окно предпросмотра либо снять с него фокус клавиш.
focusDesktopAttachedMovieKeys = function(note) {
    desktopAttachedMovieKeyNote = false;
    if (note && !note.closed && note.preview && note.preview.remoteMovie) {
        desktopAttachedMovieKeyNote = note;
    }
};


// EN: Handle playback shortcuts for the selected attached note via the toolbar.
// RU: Передать сочетания клавиш исполнения из выбранного окна через панель.
handleDesktopAttachedMovieKey = function(kind, code, phase, control) {
    var note = desktopAttachedMovieKeyNote;
    var hit = 0;
    if (note && !note.closed && note.preview && kind == 1 && phase && !control &&
        (!desktopEditorShift || code == 122) && !desktopField && !desktopMenuOpen && !desktopClipMenu) {
        if (code == 116) {
            hit = 11;
        } else {
            if (code == 121) {
                hit = 13;
            } else {
                if (code == 122) {
                    hit = 12;
                    if (desktopEditorShift) {
                        hit = 14;
                    }
                }
            }
        }
        if (hit) {
            var sent = _root.controlDesktopAttachedMovie(hit);
        }
    }
    return hit != 0;
};
