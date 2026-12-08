// Copyright (c) 2026 bhgv
// EN: Maintain line breakpoints for a frozen scene and acknowledge them from its VM.
// RU: Хранить точки строк снимка сцены и подтверждать их из его VM.


// EN: Toggle or explicitly set a line in this document's script, preserving other scopes.
// RU: Переключить либо явно задать точку строки, сохраняя остальные области документа.
putDesktopMoviePoint = function(editor, unit, line, enabled, toggle, condition) {
    var points = editor.moviePoints;
    if (!points) {
        points = [];
        editor.moviePoints = points;
    }
    var point = false;
    var at = 0;
    while (!point && at < points.length) {
        var item = points[at];
        if (item[0] == unit && item[1] == line) {
            point = item;
        }
        at = at + 1;
    }
    if (!point && points.length < 128 && unit && line) {
        point = [unit, line, false, false, "", false, false];
        var added = points.push(point);
    }
    if (point) {
        if (toggle) {
            enabled = !point[2];
        }
        point[2] = !!enabled;
        point[3] = false;
        if (editor.sceneDebug && editor.moviePointQueue) {
            var request = [point, !!enabled, condition || ""];
            point[6] = request;
            var queued = editor.moviePointQueue.push(request);
            var awake = _root.wakeDesktopSVGDebug(editor);
        }
    }
    return !!point;
};


// EN: Reset acknowledgement state at a new guest and resend enabled lines in order.
// RU: Сбросить подтверждения при новом госте и по очереди передать включённые точки.
startDesktopMoviePoints = function(editor) {
    editor.moviePointQueue = [];
    editor.moviePointPending = false;
    editor.moviePointAck = 0;
    editor.movieResume = false;
    editor.movieLeavingStop = 0;
    var points = editor.moviePoints;
    var at = 0;
    while (at < points.length) {
        var point = points[at];
        point[3] = false;
        point[5] = false;
        point[6] = false;
        if (point[2]) {
            var request = [point, true, point[4]];
            point[6] = request;
            var queued = editor.moviePointQueue.push(request);
        }
        at = at + 1;
    }
};


// EN: Update the gutter and show a useful diagnosis for a line without executable code.
// RU: Обновить поле строк и сообщить, если в строке нет исполняемого кода.
showDesktopMoviePoint = function(editor, point, status, expression) {
    var draft = editor.movieSource;
    var message = "Line " + point[1] + " has no executable ActionScript in this movie.";
    if (status && expression) {
        message = "Could not set breakpoint condition at line " + point[1] + ".";
    }
    if (!status) {
        message = "Breakpoint cleared at line " + point[1] + ".";
        if (point[3]) {
            message = "Breakpoint set at line " + point[1] + ".";
        }
    }
    if (draft && draft.debugUnit == point[0]) {
        draft.message = message;
        var painted = _root.paintDesktopBreakpoints(draft);
        var shown = _root.showDesktopClipSource(draft);
    }
    if (editor.movieWatch) {
        editor.movieWatch.sourceNote = message;
    }
};


// EN: Advance one breakpoint command at a time; resume only after points are acknowledged.
// RU: Выдать по одной команде точки. Продолжить только после подтверждения точек.
pumpDesktopMoviePoints = function(editor, guest) {
    var active = editor.moviePointPending;
    var ack = guest.debugPointAck;
    if (active && ack != editor.moviePointAck) {
        editor.moviePointAck = ack;
        editor.moviePointPending = false;
        var point = active[0];
        var status = guest.debugPointStatus;
        if (!status) {
            point[5] = active[1];
            point[4] = active[2];
        }
        if (point[6] == active) {
            point[2] = point[5];
            point[3] = point[5];
            point[6] = false;
            var shown = _root.showDesktopMoviePoint(editor, point, status, active[2]);
        }
    }
    if (!editor.moviePointPending) {
        var next = editor.moviePointQueue[0];
        if (next) {
            var point = next[0];
            if (guest.point(point[0], point[1], next[1] * 1, next[2] || "")) {
                editor.moviePointPending = editor.moviePointQueue.shift();
            }
        } else {
            var resume = editor.movieResume;
            if (resume) {
                editor.movieResume = false;
                var sent = _root.sendDesktopMovieDebug(editor, guest, resume[0], resume[1]);
            }
        }
    }
};


// EN: Use the normal source worker to find the caret's source line before toggling F9.
// RU: Узнать строку курсора штатным потоком исходника перед переключением F9.
toggleDesktopMovieCaretPoint = function(draft, enabled, toggle) {
    var queued = _root.queueDesktopEditorJob(draft, ["breakPoint"], function(reply) {
        if (!draft.closed && reply[2]) {
            var changed = _root.putDesktopMoviePoint(draft.editor, draft.debugUnit, reply[2], enabled, toggle);
            var markers = _root.paintDesktopBreakpoints(draft);
            var shown = _root.presentDesktopEditor(draft.pane);
        }
    }, false);
};


// EN: Materialize just this scope's enabled, pending and current-line markers.
// RU: Подготовить включённые, ожидающие и текущую строки только данной области.
desktopMoviePointLines = function(draft) {
    var result = [];
    var points = draft.editor.moviePoints;
    var at = 0;
    while (at < points.length) {
        var point = points[at];
        if (point[0] == draft.debugUnit && point[2]) {
            var marker = 1;
            if (point[3]) {
                marker = 2;
                if (point[4]) {
                    marker = 3;
                }
            }
            result["l" + point[1]] = marker;
        }
        at = at + 1;
    }
    return result;
};
