// Copyright (c) 2026 bhgv
// EN: Select a frame and layer together and coalesce drag seeks in queue order.
// RU: Выбирать кадр и слой вместе и объединять переходы при движении по шкале.


// EN: Decode a ruler or exposure hit into the exact worker layer and frame.
// RU: Преобразовать попадание по шкале или экспозиции в точный слой и кадр.
desktopSVGTimelineTarget = function(editor, code) {
    var target = [];
    if (Math.max(0, code - 100) * !Math.max(0, code - 220)) {
        target = [editor.frame[9][1], code - 100];
    }
    if (Math.max(0, code - 256) * !Math.max(0, code - 1216)) {
        var cell = code - 257;
        var layer = Math.floor(cell / 120);
        if (editor.frame[9][2][layer]) {
            target = [layer, cell - 120 * layer + 1];
        }
    }
    return target;
};


// EN: Choose the viewport-sized page that contains the given one-based frame.
// RU: Выбрать страницу по ширине окна, содержащую кадр с нумерацией от единицы.
revealDesktopSVGTimelineFrame = function(editor, frame) {
    var columns = editor.scenePalette.timelineGrid[1];
    if (!columns) {
        columns = 12;
    }
    editor.timelineOrigin = Math.min(121 - columns, 1 + columns * Math.floor((frame - 1) / columns));
};


// EN: Page the owner's ruler in the given direction and report a change.
// RU: Перелистнуть шкалу в заданном направлении и сообщить об изменении.
pageDesktopSVGTimeline = function(editor, direction) {
    var columns = editor.scenePalette.timelineGrid[1];
    var origin = Math.min(121 - columns, Math.max(1, editor.timelineOrigin + columns * direction));
    var changed = !!(origin - editor.timelineOrigin);
    editor.timelineOrigin = origin;
    return changed;
};


// EN: Scroll the visible slice of front-to-back layer rows within its bounds.
// RU: Прокрутить видимую часть дорожек от передней к задней в её пределах.
scrollDesktopSVGTimelineLayers = function(editor, delta) {
    var rows = editor.scenePalette.timelineGrid[3];
    var layers = editor.frame[9][2].length;
    var next = Math.max(0, Math.min(layers - rows, editor.timelineLayerTop + delta));
    var changed = !!(next - editor.timelineLayerTop);
    editor.timelineLayerTop = next;
    return changed;
};


// EN: Update only the last unsent seek from this contact. Other replies,
// edits and snapshots keep their exact places in the document queue.
// RU: Заменить лишь последний неотправленный переход этого захвата. Остальные
// ответы, правки и снимки сохраняют свои места в очереди документа.
queueDesktopSVGTimelineScrub = function(editor, contact, frame) {
    if (frame - contact.lastFrame) {
        contact.lastFrame = frame;
        editor.sceneNotice = "";
        var message = ["scene", "cell", [contact.layer, frame]];
        var last = editor.queue[editor.queue.length - 1];
        if (!!last.scrub * !(last.scrub - contact.scrub)) {
            last[0] = message;
        } else {
            var entry = [message, false];
            entry.scrub = contact.scrub;
            var queued = editor.queue.push(entry);
        }
        var sent = _root.sendDesktopEditorJob(editor);
    }
};


// EN: Capture the pressed row and ruler. X is the screen press coordinate
// used to distinguish a click from a subsequent drag of an exact key.
// RU: Захватить дорожку и шкалу. Экранный x нажатия позволяет отличить
// щелчок по ключу от его перетаскивания.
beginDesktopSVGTimelineScrub = function(editor, contact, x) {
    var target = _root.desktopSVGTimelineTarget(editor, contact.command);
    if (target.length && editor.sceneTab == 2 && editor.timelineGridMode && !editor.objectIdEdit.pending) {
        var closed = _root.closeDesktopSVGId(editor);
        var stopped = _root.stopDesktopSVGPlayback(editor);
        var ended = _root.stopDesktopSVGTest(editor);
        var palette = editor.scenePalette;
        var grid = palette.timelineGrid;
        editor.timelineScrubSerial = editor.timelineScrubSerial + 1;
        contact.scrub = editor.timelineScrubSerial;
        contact.layer = target[0];
        contact.lastFrame = 0;
        contact.firstFrame = editor.timelineOrigin;
        contact.left = palette._x + palette.controls._x + grid[0];
        contact.columns = grid[1];
        contact.cellWidth = grid[2];
        var captured = _root.captureDesktopSVGKeyDrag(editor, contact, target, x);
        contact.command = 0;
        var moved = _root.queueDesktopSVGTimelineScrub(editor, contact, target[1]);
    }
};


// EN: Seek within the captured page even when the pointer leaves the row.
// RU: Перейти по захваченной странице, даже если указатель покинул строку.
moveDesktopSVGTimelineScrub = function(editor, contact, x) {
    var column = Math.floor((x - contact.left) / contact.cellWidth);
    var frame = contact.firstFrame + Math.max(0, Math.min(contact.columns - 1, column));
    var queued = _root.queueDesktopSVGTimelineScrub(editor, contact, frame);
};
