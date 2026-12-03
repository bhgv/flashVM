// Copyright (c) 2026 bhgv
// EN: Deliver adjacent frames one fragment at a time behind normal document work.
// RU: Доставлять соседние кадры по одной части после штатных операций документа.


// EN: Check a requested playhead and authored revision against the latest view.
// RU: Сопоставить запрошенный курсор и ревизию с последним представлением.
matchesDesktopSVGOnion = function(editor) {
    var request = editor.onionRequest;
    return !!request * !(request[0] - editor.frame[9][0]) * !(request[1] - editor.frame[6]);
};


// EN: Ask the SVG worker for ordered path IDs at the two adjacent frames.
// An obsolete or refused request cannot publish its paths to a rebound pane.
// RU: Запросить у потока упорядоченные ID путей двух соседних кадров.
// Устаревший или отклонённый запрос не публикует пути в новой панели.
requestDesktopSVGOnion = function(editor) {
    var generation = editor.geometry;
    editor.onionTicket = editor.onionTicket + 1;
    var ticket = editor.onionTicket;
    var request = [editor.frame[9][0], editor.frame[6], ticket, false];
    editor.onionRequest = request;
    var queued = _root.queueDesktopEditorJob(editor, ["onion", ticket, request[0], request[1]], function(result) {
        if (!editor.closed * !(editor.geometry - generation) * !(result[2] - editor.onionRequest[2]) *
            _root.matchesDesktopSVGOnion(editor) * !!result[3]) {
            if (!editor.onionLayers) {
                var previous = _root.makeDesktopSVGOnionLayer(editor, 1);
                var next = _root.makeDesktopSVGOnionLayer(editor, 2);
                editor.onionLayers = [previous, next];
            }
            var side = 0;
            while (Math.max(0, editor.onionLayers.length - side)) {
                var layer = editor.onionLayers[side];
                layer.ticket = ticket;
                var updated = _root.updateDesktopSVGPaths(editor, layer, result[3][side]);
                side = side + 1;
            }
            request[3] = true;
            var shown = _root.finishDesktopSVGFrame(editor);
        }
    });
};


// EN: At idle, ask for a fresh pair or one fragment of the first unfinished
// path. An in-flight image decoder retains that path until its callback.
// RU: В паузе запросить пару кадров или часть первого незавершённого пути.
// Запущенный декодер удерживает путь до своего ответа.
pumpDesktopSVGOnion = function(editor) {
    if (_root.desktopSVGOnionActive(editor) * !!editor.task * !editor.pending * !editor.queue.length) {
        if (_root.matchesDesktopSVGOnion(editor)) {
            if (editor.onionRequest[3]) {
                var layer = editor.onionLayers[0];
                var state = _root.firstDesktopSVGOnionPath(layer);
                if (!state) {
                    layer = editor.onionLayers[1];
                    state = _root.firstDesktopSVGOnionPath(layer);
                }
                if (!!state * !state.imageTask) {
                    var queued = _root.collectDesktopSVGPath(editor, layer, state, state.offset);
                }
            }
        } else {
            var requested = _root.requestDesktopSVGOnion(editor);
        }
    }
};
