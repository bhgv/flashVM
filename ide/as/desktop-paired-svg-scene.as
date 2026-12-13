// Copyright (c) 2026 bhgv
// EN: Bind private SVG workers to scene clips using slot generations.
// RU: Привязывать отдельные потоки SVG к клипам по поколению слота.


// EN: Admit a pane generation only for the current staged scene ticket.
// RU: Принять поколение панели только по билету подготовленного снимка.
stageDesktopSVG = function(kind, wire) {
    var slot = ("0x" + wire.substr(37, 8)) * 1;
    if (!kind.indexOf("00010035") * !wire.substr(29, 8).indexOf(desktopTicket) * slot * !Math.max(0, slot - 8)) {
        desktopStagedSVG[slot] = [("0x" + wire.substr(53, 8)) * 1, ("0x" + wire.substr(45, 8)) * 1,
            ("0x" + wire.substr(61, 8)) * 1, ("0x" + wire.substr(69, 8)) * 1];
    }
};


// EN: Fetch the canonical file snapshot on the source transport thread.
// RU: Получить канонический снимок файла в потоке файлового обмена.
loadDesktopSVG = function(editor) {
    var loaded = _root.queueDesktopEditorExchange(editor, "r", [], 0, 0, function(result) {
        if (!editor.closed) {
            var reply = result.value;
            if (!result.status * !!reply * !reply.indexOf("k")) {
                editor.base = ("0x" + reply.substr(1, 8)) * 1;
                editor.saved = ("0x" + reply.substr(9, 8)) * 1;
                var started = _root.startDesktopSVG(editor, reply.substr(41));
            } else {
                var failed = _root.desktopEditorError(editor, "Cannot load SVG snapshot");
            }
        }
    });
};


// EN: Allocate the owner-side queue and stable generation for one SVG slot.
// RU: Создать очередь владельца и сохранить поколение SVG-слота.
makeDesktopSVG = function(slot, info) {
    var svg = [];
    svg.slot = slot;
    svg.instance = info[0];
    svg.base = info[1];
    svg.saved = info[2];
    svg.synced = 0;
    svg.isVector = true;
    svg.geometry = 0;
    svg.plans = [];
    svg.toolJobs = 0;
    svg.objectIdSerial = 0;
    svg.sceneDelivery = 0;
    svg.sceneImages = [];
    svg.sceneImageOrder = [];
    svg.sceneTab = 1;
    svg.scenePanelKey = "";
    svg.sceneListTop = [0, 0, 0, 0]; // EN/RU: Scroll offsets per list tab / прокрутка по вкладкам списка.
    svg.libraryCursor = 0;
    svg.librarySlot = 0; // EN/RU: Stable selected definition / номер выбранного определения.
    svg.clipDrafts = []; // EN/RU: Open source drafts by library slot / окна кода по номеру записи.
    svg.timelineGridMode = false; // EN/RU: The vertical frame list opens first / сначала открывается список кадров.
    svg.timelineOrigin = 1;
    svg.timelineLayerTop = 0;
    svg.timelineScrubSerial = 0;
    svg.onionEnabled = false;  // EN/RU: Pane preference / настройка панели.
    svg.onionTicket = 0;      // EN/RU: Latest sample request / последний запрос кадров.
    svg.sceneNotice = "";
    svg.queue = [];
    return svg;
};


// EN: Bind retained document workers to a newly committed scene.
// RU: Привязать потоки документов к новому опубликованному снимку.
commitDesktopSVG = function() {
    if (desktopClipMenu) {
        var closedMenu = _root.closeDesktopSVGClipMenu(false);
    }
    var hold = _root.cancelDesktopClipHold();
    desktopSVGActive = 0;
    var slot = 1;
    while (Math.max(0, 9 - slot)) {
        var info = desktopStagedSVG[slot];
        var editor = desktopSVG[slot];
        if (info) {
            if (!editor + !!(editor.instance - info[0]) + !!Math.max(0, info[1] - editor.base)) {
                var position = false;
                var onion = false;
                if (!!editor * !(editor.instance - info[0])) {
                    position = editor.scenePalettePosition;
                    onion = editor.onionEnabled;
                }
                var stopped = _root.retireDesktopEditor(editor);
                editor = _root.makeDesktopSVG(slot, info);
                editor.scenePalettePosition = position;
                editor.onionEnabled = onion;
                desktopSVG[slot] = editor;
                var loaded = _root.loadDesktopSVG(editor);
            }
            editor.saved = info[2];
            editor.geometry = editor.geometry + 1;
            editor.pathIds = [];
            var pane = desktopStagedEditorClips[slot];
            var bound = _root.bindDesktopSVG(editor, pane);
            if (info[3] * !!pane) {
                desktopSVGActive = slot;
            }
            if (!!editor.frame * !!pane) {
                var painted = _root.paintDesktopSVGPane(editor);
            }
        } else {
            var stopped = _root.retireDesktopEditor(editor);
            desktopSVG[slot] = false;
        }
        slot = slot + 1;
    }
    var raised = _root.raiseDesktopScenePalette(desktopSVG[desktopSVGActive]);
    var draft = desktopClipFocus;
    if (draft) {
        var focused = _root.focusDesktopClipWindow(draft);
    }
    var review = desktopLibraryRemoval;
    if (review) {
        if (review.editor.closed) {
            var closed = _root.closeDesktopLibraryRemoval();
        } else {
            var painted = _root.paintDesktopLibraryRemoval(review, desktopFrontWidth, desktopFrontHeight);
        }
    }
};


// EN: Retire cached path plans when switching independently authored timelines.
// RU: Снять старые планы контуров при переключении независимых таймлайнов.
refreshDesktopSVGScope = function(editor, before, after) {
    var changed = !!before * !after + !before * !!after + !!before * !!after * !!(before - after);
    if (changed * !!editor.paths) {
        var stopped = _root.stopDesktopSVGPlayback(editor);
        var onion = _root.resetDesktopSVGOnion(editor);
        var cleared = _root.updateDesktopSVGPaths(editor, editor, []);
        if (!(editor.sceneTab - 2)) {
            var revealed = _root.revealDesktopSVGTimelineFrame(editor, editor.frame[9][0]);
        }
    }
};
