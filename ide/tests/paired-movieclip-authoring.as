// Copyright (c) 2026 bhgv
// EN: Exercise MovieClip authoring through the live document and source workers.
// RU: Проверить редактирование MovieClip через штатные потоки документа и кода.

clipTestReopen = false; // EN/RU: Reopen only / только повторное открытие.
clipTestWait = 0;       // EN/RU: Wait for draft (1) or apply (2) / ожидание окна (1) или записи (2).
clipTestWindow = 0;     // EN/RU: Real draft window identity / ID открытого окна.
clipTestSource = "this._x = 145;\nthis.proof = this._name;\nthis.left._x = 9;\ntrace(\"clip started: Привет\");\n";
clipTestTurns = 0;      // EN/RU: Guest startup wait / ожидание запуска ролика.
clipTestLaunched = false; // EN/RU: Separate Test invocation / отдельный запуск проверки.

vectorAuthoringSteps = [
    ["tool", 18],
    ["point", 1, 84, 84, 4, false],
    ["point", 2, 365, 270, 4, false],
    ["point", 3, 365, 270, 4, false],
    ["clipContext", 120, 130, 4],
    ["makeClip", 1],
    ["typeClip"],
    ["applyClip"]
].concat([
    ["clipField", 84, "Pair"],
    ["clipField", 85, "LinkedPair"],
    ["checkClip"],
    ["nameInstance", "bundle"],
    ["editClip", 1],
    ["editClip", 0],
    ["placeClip"],
    ["nameInstance", "second"]
], [
    ["point", 1, 618, 139, 4, false],
    ["point", 3, 618, 139, 4, false],
    ["makeClip", 0],
    ["tool", 25],
    ["scene", "assetRemove", 2],
    ["checkRemoval"]
]);

clipTestDefaultStep = vectorAuthoringStep;   // EN/RU: Ordinary command route / штатные команды.
clipTestDefaultTurn = onTerminalEvent;       // EN/RU: Save and export observer / запись и экспорт.


// EN: Report a rejected authoring operation through the test's writable VFS.
// RU: Записать отказ операции в тестовую файловую систему.
failMovieClipAuthoring = function(step) {
    vectorAuthoringFailure = true;
    var frame = desktopSVG[1].frame;
    var file = _root.writeVectorAuthoringFailure("MovieClip step failed: " + step.join(" ") +
        " library=" + frame[9][3].join("/") + " shapes=" + frame[8].join(",") + " status=" + frame[9][5]);
    var observed = file.onDone(function(result) {
        desktopOutgoing = "fvd1:000000010000000100010003000000000000000000000000";
    });
};


// EN: Apply higher-level code and asset commands through the desktop owner.
// RU: Выполнить команды кода и ресурсов через владельца рабочего стола.
vectorAuthoringStep = function(editor, step) {
    var op = step[0];
    var draft = editor.clipDrafts[1];
    var entry = _root.desktopClipEntry(editor, 1);
    var good = true;
    if (!op.indexOf("makeClip")) {
        var grouped = _root.groupDesktopClipSelection(editor, step[1]);
        clipTestWait = step[1];
    } else {
        if (!op.indexOf("typeClip")) {
            clipTestWindow = draft.windowId;
            var raised = _root.openDesktopClipSource(editor, 1);
            good = !(clipTestWindow - desktopClipFocus.windowId);
            var typed = _root.handleDesktopClipWindowKey(draft, 4, 0, 0, clipTestSource, false);
        } else {
            if (!op.indexOf("applyClip")) {
                var previous = [draft.x, draft.y, draft.pane._hitWidth, editor.pane._hitWidth];
                var max = _root.pressDesktopClipButton(draft, 9);
                good = draft.maximized * Math.max(0, draft.pane._hitWidth - previous[2]) *
                    !(editor.pane._hitWidth - previous[3]);
                var normal = _root.pressDesktopClipButton(draft, 9);
                good = good * !(draft.x - previous[0]) * !(draft.y - previous[1]) *
                    !(draft.pane._hitWidth - previous[2]);
                good = good * !!draft.pane.buttons.getInstanceAtDepth(1) *
                    !draft.pane.buttons.getInstanceAtDepth(2) * !!draft.pane.buttons.getInstanceAtDepth(3);
                var applied = _root.pressDesktopClipButton(draft, 1);
                clipTestWait = 2;
            } else {
                good = _root.clipTestAssetStep(editor, step, entry, draft);
            }
        }
    }
    if (!good) {
        var failed = _root.failMovieClipAuthoring(step);
    }
    return good;
};


// EN: Verify library identity, separate geometry editing and ordered placement.
// RU: Проверить ID библиотеки, отдельное редактирование геометрии и размещение.
clipTestAssetStep = function(editor, step, entry, draft) {
    var op = step[0];
    var good = true;
    if (!op.indexOf("clipField")) {
        var field = _root.pressDesktopLibraryClip(editor, step[1]);
        var typed = _root.handleDesktopSVGIdKey(editor, 4, 0, 0, step[2], false);
        var submitted = _root.handleDesktopSVGIdKey(editor, 1, 13, 1, "", false);
    } else {
        if (!op.indexOf("checkClip")) {
            good = !!entry[5] * !entry[1].indexOf("Pair") * !entry[4].indexOf("LinkedPair") *
                !(draft.windowId - clipTestWindow) * !draft.title.indexOf("Pair");
        } else {
            if (!op.indexOf("nameInstance")) {
                var queued = _root.queueDesktopEditorJob(editor, ["name", editor.frame[5][2], step[1]], false);
            } else {
                if (!op.indexOf("editClip")) {
                    good = !(!!editor.frame[9][12] - !step[1]);
                    var edited = _root.pressDesktopLibraryClip(editor, 59);
                } else {
                    if (!op.indexOf("placeClip")) {
                        good = !editor.frame[9][12];
                        var tap = _root.tapDesktopLibraryClip(editor, 210, 220, 1000);
                        var tapped = _root.tapDesktopLibraryClip(editor, 210, 220, 1130);
                    } else {
                        if (!op.indexOf("checkRemoval")) {
                            good = !(editor.frame[9][3].length - 1) * !(editor.frame[2].length - 2);
                        } else {
                            good = _root.clipTestDefaultStep(editor, step);
                        }
                    }
                }
            }
        }
    }
    return good;
};


// EN: Wait for the ordinary code worker and compiler acknowledgements.
// RU: Дождаться ответов штатного редактора и компилятора исходников.
onTerminalEvent = function() {
    var editor = desktopSVG[1];
    var draft = editor.clipDrafts[1];
    var delay = 0;
    if (clipTestReopen) {
        vectorAuthoringAt = vectorAuthoringSteps.length;
    }
    if (clipTestWait) {
        delay = _root.vectorAuthoringTerminal();
        if (!(clipTestWait - 1) * !!draft.frame * !draft.applying) {
            clipTestWait = 0;
            delay = 0;
        }
        if (!(clipTestWait - 2)) {
            clipTestTurns = clipTestTurns + 1;
            if (!draft * !clipTestLaunched) {
                var accepted = editor.frameActions[0];
                if (accepted[0].length * accepted[1].length) {
                    clipTestLaunched = true;
                    var tested = _root.testDesktopSVGMovie(editor, 1);
                    var output = _root.showDesktopSVGTestOutput(editor);
                } else {
                    var failed = _root.failMovieClipAuthoring(["Accept discarded checked actions"]);
                }
            }
            if (!!editor.movieNote.pane * !(editor.movieOutput.indexOf("clip started: Привет"))) {
                var stopped = _root.stopDesktopSVGTest(editor);
                var dismissed = _root.closeDesktopFloatingNote(editor.movieNote);
                clipTestWait = 0;
                delay = 0;
            } else {
                if (Math.max(0, clipTestTurns - 600)) {
                    var failed = _root.failMovieClipAuthoring(["Accept, then Test", draft.message, editor.movieOutput]);
                }
            }
        }
    } else {
        delay = _root.clipTestDefaultTurn();
    }
    // EN: Schedule the fixture's next observation when the application has no more queued input.
    // RU: Запланировать следующую проверку, когда очередь ввода приложения пуста.
    if (!vectorAuthoringFailure * (!vectorAuthoringExported + !!editor.sceneExport) * Math.max(0, 0 - delay)) {
        delay = 15;
    }
    return delay;
};
