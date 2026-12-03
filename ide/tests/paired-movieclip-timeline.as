// Copyright (c) 2026 bhgv
// EN: Exercise nested timelines, close negotiation and reviewed deletion on live owners.
// RU: Проверить вложенные таймлайны, защиту кода и удаление в штатных потоках.

clipTimelineReopen = false; // EN/RU: Reopen the finished scene / открыть готовую сцену.
clipTimelinePause = "";    // EN/RU: Pending asynchronous step / ожидающая команда.
clipTimelineSource = "this.first = this._name;\n"; // EN/RU: Code window content / текст окна кода.
clipTimelineThird = "746869732e7068617365203d20227468697264223b0a746869732e6d61726b2e5f78203d2032313b0a";
clipTimelineTurn = onTerminalEvent; // EN/RU: Standard save observer / штатная запись.
clipTimelineStep = vectorAuthoringStep; // EN/RU: Ordinary editing route / штатный ввод.

vectorAuthoringSteps = [
    ["tool", 18],
    ["point", 1, 150, 150, 4, false],
    ["point", 3, 150, 150, 4, false],
    ["scene", "linkFrame", "5"],
    ["scene", "keyStop", 0],
    ["point", 1, 84, 84, 4, false],
    ["point", 2, 365, 270, 4, false],
    ["point", 3, 365, 270, 4, false]
].concat([
    ["groupClip", 1],
    ["draftOpen"],
    ["draftClose"],
    ["nameObject", "bundle"],
    ["scene", "symbolEdit", 1],
    ["scene", "layerAdd", "Motion"],
    ["scene", "seek", 3],
    ["scene", "keyBlank", 0]
], [
    ["tool", 2],
    ["point", 1, 55, 166, 4, false],
    ["point", 3, 115, 205, 4, false],
    ["tool", 18],
    ["point", 1, 56, 167, 3, false],
    ["point", 3, 56, 167, 3, false],
    ["nameObject", "mark"],
    ["frameLabel", 3, "arrival"]
], [
    ["putFrameSource", 3, clipTimelineThird, false],
    ["scene", "keyStop", 0],
    ["scene", "cell", [0, 1]],
    ["point", 1, 190, 85, 4, false],
    ["point", 3, 190, 85, 4, false],
    ["scene", "linkFrame", "arrival"],
    ["groupClip", 0]
], [
    ["nameObject", "inside"],
    ["scene", "symbolEdit", 2]
], [
    ["scope", 2, 1],
    ["scene", "symbolExit", 0],
    ["scope", 1, 1],
    ["scene", "symbolExit", 0],
    ["scope", 0, 1]
], [
    ["point", 1, 618, 139, 4, false],
    ["point", 3, 618, 139, 4, false]
], [
    ["groupClip", 0],
    ["scene", "place", 3],
    ["scene", "symbolEdit", 1],
    ["scene", "cell", [1, 3]],
    ["scene", "place", 3],
    ["scene", "symbolExit", 0],
    ["review"],
    ["confirmReview"]
], [
    ["undoDelete", 5, 3],
    ["undoDelete", 6, 2],
    ["scope", 0, 1]
]);


// EN: Report the current command and worker status through the fixture's VFS.
// RU: Записать текущую команду и состояние потока в тестовую файловую систему.
failClipTimeline = function(editor, step) {
    vectorAuthoringFailure = true;
    var job = _root.writeVectorAuthoringFailure("MovieClip timeline " + step.join(" ") +
        " at " + vectorAuthoringAt + " scope=" + editor.frame[9][12] + " frame=" + editor.frame[9][0] +
        " names=" + editor.frame[8].join(",") + " status=" + editor.frame[9][5]);
    var done = job.onDone(function(result) {
        desktopOutgoing = "fvd1:000000010000000100010003000000000000000000000000";
    });
};


// EN: Send the everyday authoring commands and await asynchronous local operations.
// RU: Выполнить штатные операции и дождаться асинхронных местных окон.
vectorAuthoringStep = function(editor, step) {
    var op = step[0];
    var good = true;
    if (!op.indexOf("groupClip")) {
        var grouped = _root.groupDesktopClipSelection(editor, step[1]);
    } else {
        if (!op.indexOf("draftOpen")) {
            clipTimelinePause = "open";
        } else {
            if (!op.indexOf("draftClose")) {
                var draft = editor.clipDrafts[1];
                var typed = _root.handleDesktopClipWindowKey(draft, 4, 0, 0, clipTimelineSource, false);
                var closing = _root.handleDesktopClipWindowKey(draft, 1, 87, 1, "", true);
                clipTimelinePause = "close";
            } else {
                good = _root.clipTimelineLibraryStep(editor, step);
            }
        }
    }
    if (!good) {
        var failed = _root.failClipTimeline(editor, step);
    }
    return good;
};


// EN: Assert cursor restoration and exercise the real library reference review.
// RU: Проверить возврат курсора и штатный список ссылок библиотеки.
clipTimelineLibraryStep = function(editor, step) {
    var op = step[0];
    var good = true;
    if (!op.indexOf("scope")) {
        good = !(editor.frame[9][12] - step[1]) * !(editor.frame[9][0] - step[2]);
    } else {
        if (!op.indexOf("nameObject")) {
            good = !!editor.frame[5].length;
            var queued = _root.queueDesktopEditorJob(editor, ["name", editor.frame[5][2], step[1]], false);
        } else {
            if (!op.indexOf("review")) {
                var reviewed = _root.requestDesktopLibraryRemoval(editor, 3, 3);
                clipTimelinePause = "review";
            } else {
                if (!op.indexOf("confirmReview")) {
                    var refs = desktopLibraryRemoval.plan[3];
                    good = !(refs.length - 2) * !refs[0].join("|").indexOf("Stage|Layer_1|1|2") *
                        !refs[1].join("|").indexOf("MovieClip1|Motion|3|1");
                    var removed = _root.pressDesktopLibraryRemoval(desktopLibraryRemoval, 3);
                } else {
                    if (!op.indexOf("undoDelete")) {
                        var undone = _root.queueDesktopEditorJob(editor, ["tool", step[1]], function(reply) {
                            var applied = _root.applyDesktopSVG(editor, reply);
                            if (reply[9][3].length - step[2]) {
                                var failed = _root.failClipTimeline(editor, step);
                            }
                        });
                    } else {
                        good = _root.clipTimelineStep(editor, step);
                    }
                }
            }
        }
    }
    return good;
};


// EN: Confirm Keep Editing retains the typed buffer, then Apply & Close it.
// RU: Проверить сохранность набранного после отмены и применить при закрытии.
clipTimelineWait = function(editor, wait) {
    var draft = editor.clipDrafts[1];
    if (!wait.indexOf("open") * !!draft.frame + !wait.indexOf("review") * !!desktopLibraryRemoval) {
        clipTimelinePause = "";
    }
    if (!wait.indexOf("close") * !!draft.confirmClose) {
        var kept = _root.chooseDesktopClipClose(draft, 8);
        if (draft.frame[2].indexOf("this.first")) {
            var failed = _root.failClipTimeline(editor, ["keepDraft"]);
        }
        var closing = _root.requestDesktopClipClose(draft, false, false);
        clipTimelinePause = "apply";
    }
    if (!wait.indexOf("apply") * !!draft.confirmClose * !draft.applying) {
        var applied = _root.chooseDesktopClipClose(draft, 6);
        clipTimelinePause = "retire";
    }
    if (!wait.indexOf("retire") * !draft) {
        clipTimelinePause = "";
    }
};


// EN: Keep the ordinary desktop active while awaiting the current command.
// RU: Продолжить работу штатного рабочего стола в ожидании команды.
onTerminalEvent = function() {
    if (clipTimelineReopen) {
        vectorAuthoringAt = vectorAuthoringSteps.length;
    }
    var delay = 0;
    var wait = clipTimelinePause;
    if (wait) {
        delay = _root.vectorAuthoringTerminal();
        var observed = _root.clipTimelineWait(desktopSVG[1], wait);
        if (!clipTimelinePause) {
            delay = 0;
        }
    } else {
        delay = _root.clipTimelineTurn();
    }
    return delay;
};
