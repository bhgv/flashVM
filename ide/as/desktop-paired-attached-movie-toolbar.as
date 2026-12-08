// Copyright (c) 2026 bhgv
// EN: Route preview toolbar clicks through the attached debugger session.
// RU: Направлять кнопки предпросмотра в подключённую отладочную сессию.

desktopAttachedMovieKeyNote = false; // Floating note explicitly chosen for shortcut input.
desktopDebugMenuAttached = false; // Last explicitly chosen debugger target, even while the menu has focus.


// EN: Send the attached command shared by the toolbar and focused debugger shortcuts.
// RU: Передать подключённой цели общую команду панели и клавиатуры.
controlDesktopAttachedMovie = function(hit) {
    var actions = [39, 40, 41, 42, 54, 50];
    var queued = desktopChromeCommands.push([1, actions[hit - 10], ""]);
    if (hit < 15) {
        var refreshed = _root.refreshDesktopAttachedMovie(desktopAttachedMovie);
    }
};


// EN: Remember the selected attached preview note, or release its shortcut focus.
// RU: Запомнить выбранное окно предпросмотра либо снять с него фокус клавиш.
focusDesktopAttachedMovieKeys = function(note) {
    desktopAttachedMovieKeyNote = false;
    if (note && !note.closed && note.preview && note.preview.sceneDebug) {
        desktopDebugMenuAttached = note.preview.remoteMovie;
        if (desktopDebugMenuAttached) {
            desktopAttachedMovieKeyNote = note;
            if (desktopClipFocus) {
                var blurred = _root.focusDesktopClipWindow(false);
            }
        } else {
            desktopMovieDebugger = note.preview;
        }
    }
};


// EN: Resolve a playback shortcut in either attached debugger window.
// RU: Определить команду исполнения в любом окне подключённого отладчика.
desktopDebugPlaybackKey = function(code, flash) {
    var hit = 0;
    if (desktopEditorShift) {
        if (code == 122 && flash) {
            hit = 14;
        }
    } else {
        if (code == 116) {
            hit = 11;
        }
        if (code == 121) {
            hit = 13;
        }
        if (code == 122) {
            hit = 12;
        }
    }
    return hit;
};


// EN: Handle playback keys while the preview owns focus.
// RU: Обработать клавиши исполнения, когда фокус у предпросмотра.
handleDesktopAttachedMovieKey = function(kind, code, phase, control) {
    var note = desktopAttachedMovieKeyNote;
    var hit = 0;
    if (note && !note.closed && kind == 1 && phase && !control &&
        !desktopField && !desktopMenuOpen && !desktopClipMenu && !desktopDebugSourceMenu) {
        hit = _root.desktopDebugPlaybackKey(code, true);
        if (hit) {
            var sent = _root.controlDesktopAttachedMovie(hit);
        }
    }
    return hit != 0;
};
