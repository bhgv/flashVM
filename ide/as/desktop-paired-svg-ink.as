// Copyright (c) 2026 bhgv
// EN: Preserve local stroke order while asynchronous fitting finishes.
// RU: Сохранять локальный порядок мазков до завершения расчёта контура.


// EN: Give the waiting geometry thread the next released stroke.
// RU: Передать ожидающему потоку геометрии следующий завершённый мазок.
sendDesktopSVGFit = function(editor) {
    if (!!editor.fitTask * !editor.fitPending * editor.fitQueue.length) {
        var entry = editor.fitQueue.shift();
        editor.fitPending = entry;
        editor.fitSequence = editor.fitSequence + 1;
        var sent = editor.fitSend([editor.fitSequence, entry[0][4], entry[0][2], entry.fitTolerance]);
    }
};


// EN: Keep copied curve fitting in its own sleeping system thread per pane.
// RU: Считать кривые из копий данных в отдельном ожидающем потоке панели.
startDesktopSVGFit = function(editor) {
    var command = false;
    var response = false;
    var geometry = asinc function(build, operations) {
        var fit = build(operations);
        var sequence = 0;
        while (true) {
            var job = command;
            if (!!job * Math.max(0, job[0] - sequence)) {
                sequence = job[0];
                // EN: Retain the job locally during fitting. The owner submits
                // another command only after it accepts this result.
                // RU: Держать задачу локально во время расчёта. Владелец
                // пришлёт следующую команду после приёма результата.
                command = false;
                response = [sequence, fit(job[1], job[2], job[3])];
            } else {
                var input = Async.wait();
            }
        }
    };
    editor.fitSequence = 0;
    editor.fitQueue = [];
    editor.fitSend = function(message) {
        command = message;
    };
    var observed = response.onChangeVarAsinc(function(previous, current) {
        var entry = editor.fitPending;
        if (!!current * !editor.closed * !!entry * !(editor.fitSequence - current[0])) {
            entry[0][5] = current[1];
            response = false;
            entry.fitting = false;
            editor.fitPending = false;
            var sent = _root.sendDesktopEditorJob(editor);
            var next = _root.sendDesktopSVGFit(editor);
        }
    });
    editor.fitTask = geometry(_root.desktopSVGFit,
        [_root.smoothDesktopBrush, _root.straightDesktopBrush, _root.reduceDesktopBrush, _root.safeDesktopBrush,
            _root.wallDesktopBrush, _root.capDesktopBrush,
            [[_root.desktopBrushArcs, _root.desktopBrushArcFit, _root.desktopBrushArcCheck],
                [_root.desktopBrushEdges, _root.desktopBrushContacts, _root.desktopBrushLineContacts, _root.desktopBrushCircleContact],
                [_root.desktopBrushRegion, _root.desktopBrushSpan, _root.desktopBrushCoverage],
                _root.desktopBrushRing, _root.desktopBrushOutline, _root.desktopBrushSweep, _root.desktopBrushExposed,
                _root.desktopBrushGrid], _root.placeDesktopBrushFit]);
    var stopped = editor.fitTask.onDone(function(reply) {
        var removed = response.onChangeVarAsinc(null);
        editor.fitTask = false;
        if (!editor.closed) {
            // EN/RU: Keep the original samples if fitting stops / Сохранить точки при остановке расчёта.
            if (editor.fitPending) {
                editor.fitPending.fitting = false;
                editor.fitPending = false;
            }
            var at = 0;
            while (Math.max(0, editor.fitQueue.length - at)) {
                editor.fitQueue[at].fitting = false;
                at = at + 1;
            }
            editor.fitQueue = [];
            var sent = _root.sendDesktopEditorJob(editor);
        }
    });
};


// EN: Keep released vector preview visible until the committed outline arrives.
// RU: Оставить отпущенный предпросмотр до готовности принятого контура.
parkDesktopSVGInk = function(ink) {
    var editor = desktopInkPane._desktopVector;
    ink.clip = desktopInkClip;
    var queued = editor.inkPreview.push(ink);
    var entry = [["ink", desktopInkColor, ink.width, desktopInkTool, desktopInkPoints], function(result) {
        ink.committed = true;
        var drawn = _root.applyDesktopSVG(editor, result);
    }];
    if (!(desktopInkTool - 1)) {
        if (!editor.fitTask) {
            var started = _root.startDesktopSVGFit(editor);
        }
        entry.fitting = true;
        // EN/RU: Fit within the gesture's pixel grid / Учесть пиксельную сетку жеста.
        entry.fitTolerance = Math.max(1, Math.min(4, 1 / desktopPointerScale));
        var waiting = editor.fitQueue.push(entry);
    }
    var parked = editor.queue.push(entry);
    desktopInkClip = false;
    desktopInkPoints = false;
    desktopInkPane = false;
    desktopInkPointer = false;
    var fit = _root.sendDesktopSVGFit(editor);
    var sent = _root.sendDesktopEditorJob(editor);
};
