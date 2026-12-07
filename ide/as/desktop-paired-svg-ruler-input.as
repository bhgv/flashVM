// Copyright (c) 2026 bhgv
// EN: Capture guide drags and send copied construction settings to the worker.
// RU: Захватывать перенос направляющих и передавать копию разметки потоку.


// EN: Synchronize pane settings in order with subsequent gesture and geometry jobs.
// RU: Передать настройки панели в одном порядке с будущими жестами и правками.
sendDesktopSVGRulers = function(editor) {
    var rulers = _root.desktopSVGRulerState(editor);
    var settings = [rulers.snapGuides, rulers.snapNodes, rulers.vertical.slice(), rulers.horizontal.slice()];
    var queued = _root.queueDesktopEditorJob(editor, ["rulerSettings", settings], false);
    var palette = _root.paintDesktopSVGScenePanel(editor);
    var painted = _root.paintDesktopSVGRulers(editor);
    var properties = _root.paintDesktopSVGPropertyBar(editor);
    var shown = _root.presentDesktopEditor(editor.pane);
};


// EN: Set zero in document order with the current guide and contour snapping.
// RU: Установить ноль в порядке команд документа с текущими привязками.
queueDesktopSVGOrigin = function(editor, point) {
    var rulers = _root.desktopSVGRulerState(editor);
    rulers.setOrigin = false;
    rulers.originPending = true;
    var radius = Math.max(1, Math.floor(6 / point[3]));
    var queued = _root.queueDesktopEditorJob(editor, ["rulerOrigin", [point[1], point[2]], radius], function(result) {
        if (!editor.closed) {
            rulers.originPending = false;
            rulers.origin = result[2];
            var panel = _root.paintDesktopSVGScenePanel(editor);
            var ruler = _root.paintDesktopSVGRulers(editor);
            var properties = _root.paintDesktopSVGPropertyBar(editor);
            var shown = _root.presentDesktopEditor(editor.pane);
        }
    });
    var painted = _root.paintDesktopSVGRulers(editor);
    var properties = _root.paintDesktopSVGPropertyBar(editor);
    var shown = _root.presentDesktopEditor(editor.pane);
};


// EN: Add a nonduplicate guide in page coordinates, retaining the latest 32 per axis.
// RU: Добавить неповторяющуюся направляющую в координатах листа, с пределом 32 на ось.
addDesktopSVGManualGuide = function(guides, position) {
    var at = 0;
    var fresh = true;
    while (fresh * Math.max(0, guides.length - at)) {
        fresh = !!(guides[at] - position);
        at = at + 1;
    }
    if (fresh) {
        if (!Math.max(0, 32 - guides.length)) {
            var removed = guides.shift();
        }
        var added = guides.push(position);
    }
};


// EN: Capture a drag from either ruler. A click on the ruler corner prepares a new zero.
// RU: Захватить перенос с линейки. Щелчок по углу линеек включает выбор нуля.
routeDesktopSVGRulerPointer = function(kind, code, phase, x, y) {
    var handled = false;
    var contact = desktopSVGRulerContact;
    if (contact) {
        var editor = contact[0];
        if (!(kind - 8) * !(code - 6)) {
            desktopSVGRulerContact = false;
            handled = hostInput.accept();
        }
        if (!(kind - 2) * !(code - 1)) {
            if (!(phase - 3)) {
                desktopSVGRulerContact = false;
                if (!editor.closed) {
                    var point = _root.mapDesktopSVGPointer(editor, x, y);
                    if (point[0]) {
                        var state = _root.desktopSVGRulerState(editor);
                        var axis = contact[1];
                        var guides = [state.vertical, state.horizontal][axis];
                        var added = _root.addDesktopSVGManualGuide(guides, point[axis + 1]);
                        var sent = _root.sendDesktopSVGRulers(editor);
                    }
                }
            }
            handled = hostInput.accept();
        }
    } else {
        var editor = desktopPointerPane._desktopVector;
        if (!!editor.frame * !editor.closed * !editor.frameDraft * !editor.sceneTesting * !desktopSVGContact *
            !(kind - 2) * !(code - 1) * !(phase - 2)) {
            var local = [];
            local.x = x;
            local.y = y;
            var mapped = editor.paper.globalToLocal(local);
            var shape = _root.desktopSVGRulerLayout(editor);
            var left = !Math.max(0, 0 - editor.rulerWidth - local.x) * !!Math.max(0, 0 - local.x);
            var top = !Math.max(0, 0 - editor.rulerHeight - local.y) * !!Math.max(0, 0 - local.y);
            var rulers = _root.desktopSVGRulerState(editor);
            if (left * top) {
                rulers.setOrigin = !rulers.setOrigin;
                var sent = _root.sendDesktopSVGRulers(editor);
                desktopSVGRelease = [kind, code];
                handled = hostInput.accept();
            }
            if (!handled * top * !Math.max(0, 0 - local.x) * !Math.max(0, local.x - shape[0])) {
                desktopSVGRulerContact = [editor, 1];
                handled = hostInput.accept();
            }
            if (!handled * left * !Math.max(0, 0 - local.y) * !Math.max(0, local.y - shape[1])) {
                desktopSVGRulerContact = [editor, 0];
                handled = hostInput.accept();
            }
            if (!handled * rulers.setOrigin) {
                var point = _root.mapDesktopSVGPointer(editor, x, y);
                if (point[0]) {
                    var sent = _root.queueDesktopSVGOrigin(editor, point);
                    desktopSVGRelease = [kind, code];
                    handled = hostInput.accept();
                }
            }
        }
    }
    return handled;
};
