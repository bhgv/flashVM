// Copyright (c) 2026 bhgv
// EN: Run a frozen SWF and publish frames to the independent test window.
// RU: Проигрывать снимок SWF и публиковать кадры в независимом окне проверки.


// EN: Build the same bytes as export and return a copied primitive to the owner.
// RU: Собрать байты экспорта и вернуть владельцу копию в виде строки.
asinc function buildDesktopSVGTest(source, build, tools, focus) {
    var built = build(source, tools[0], tools[1], vfs, String, flash.display.BitmapData, focus, false);
    var parts = built[0];
    var result = "!Could not build the test movie";
    if (built[1]) {
        result = "!" + built[1];
    }
    if (parts) {
        var blocks = [];
        var index = 0;
        while (Math.max(0, parts.length - index)) {
            var encoded = vfs.hexBytes(parts[index]);
            var added = blocks.push(encoded);
            index = index + 1;
        }
        result = blocks.join("");
    }
    return result;
}


// EN: Close this pane's exact guest and invalidate delayed compilation callbacks.
// RU: Закрыть гостя данной панели и отменить отложенные ответы компиляции.
stopDesktopSVGTest = function(editor, keepWindow) {
    if (editor.sceneTesting) {
        editor.sceneTesting = false;
        editor.movieTicket = editor.movieTicket + 1;
        if (editor.movieTask) {
            var cancelled = editor.movieTask.cancel();
            editor.movieTask = false;
        }
        if (editor.movieTimer) {
            var cleared = clearTimeout(editor.movieTimer);
            editor.movieTimer = false;
        }
        if (editor.sceneMovie) {
            var closed = editor.sceneMovie.close();
            editor.sceneMovie = false;
        }
        if (!!desktopSVGMoviePress * !(desktopSVGMoviePress[0].slot - editor.slot)) {
            desktopSVGRelease = [desktopSVGMoviePress[1], desktopSVGMoviePress[2]];
            desktopSVGMoviePress = false;
        }
        if (!!desktopSVGMovieHover * !(desktopSVGMovieHover.slot - editor.slot)) {
            desktopSVGMovieHover = false;
        }
        editor.sceneNotice = "";
    }
    if (!!editor.movieWindow * !keepWindow) {
        var window = editor.movieWindow;
        editor.movieWindow = false;
        if (!window.closed) {
            window.preview = false;
            var closed = _root.closeDesktopFloatingNote(window);
        }
    }
};


// EN: Show the last guest output, including after stopping the preview.
// RU: Открыть последний вывод гостя, в том числе после остановки просмотра.
showDesktopSVGTestOutput = function(editor) {
    var status = editor.movieOutput;
    if (!status) {
        status = "trace() output appears here. Run Test to start the movie.";
    }
    editor.movieNote = _root.openDesktopFloatingNote(editor.movieNote, "Test Output", status,
        Math.max(100, desktopFrontWidth - 456), 54, true);
};


// EN: Retain the newest output and update a visible log without raising it again.
// RU: Сохранить последний вывод и обновить открытый журнал без смены порядка окон.
updateDesktopSVGTestOutput = function(editor, text) {
    if (!!text * (!!(text.length - editor.movieOutput.length) + !!text.indexOf(editor.movieOutput))) {
        editor.movieOutput = text;
        var shown = _root.updateDesktopFloatingNote(editor.movieNote, text);
    }
};


// EN: Retire a failed guest and keep the authoring page and controls usable.
// RU: Закрыть отказавшего гостя, сохраняя доступность листа и инструментов.
failDesktopSVGTest = function(editor, message) {
    var stopped = _root.stopDesktopSVGTest(editor, true);
    editor.sceneNotice = message;
    var summary = editor.movieOutput;
    if (editor.sceneTrace) {
        summary = editor.sceneTrace + "\n" + message;
    } else {
        summary = message;
    }
    var output = _root.updateDesktopSVGTestOutput(editor, summary);
    var window = editor.movieWindow;
    if (window) {
        var painted = _root.paintDesktopMovieWindow(window);
        var shown = _root.updateDesktopFloatingNote(window, message);
    }
    var drawn = _root.paintDesktopSVGScenePanel(editor);
    var shown = _root.finishDesktopSVGFrame(editor);
};


// EN: Step the guest once and schedule the next tick at its frozen frame rate.
// RU: Выполнить такт гостя и назначить следующий с частотой снимка ролика.
advanceDesktopSVGTest = function(editor) {
    var guest = editor.sceneMovie;
    if (!!guest * !editor.closed) {
        var running = guest.tick();
        if (guest.output) {
            editor.sceneTrace = guest.output;
            var output = _root.updateDesktopSVGTestOutput(editor, guest.output);
        }
        if (running) {
            var window = editor.movieWindow;
            var film = window.pane.getInstanceAtDepth(6);
            var changed = !film + !!(film.previewRevision - guest.revision);
            var frame = guest.frame;
            if (changed + !!(frame - editor.movieFrame)) {
                editor.movieFrame = frame;
                var painted = _root.paintDesktopMovieWindow(window);
                var controls = _root.paintDesktopSVGScenePanel(editor);
                var shown = _root.presentDesktopEditor(window.pane);
            }
            editor.movieTimer = setTimeout(function() {
                editor.movieTimer = false;
                var next = _root.advanceDesktopSVGTest(editor);
            }, 1000 / editor.sceneMovieRate);
        } else {
            var failed = _root.failDesktopSVGTest(editor,
                "Test stopped near frame " + Math.max(1, editor.movieFrame));
        }
    }
};


// EN: Freeze prior edits, compile off-owner and start a fresh test on frame one.
// RU: Зафиксировать предыдущие правки, собрать в фоне и начать с первого кадра.
testDesktopSVGMovie = function(editor, slot) {
    if (editor.sceneTesting) {
        var stopped = _root.stopDesktopSVGTest(editor);
    } else {
        if (hostInput.openMoviePreview) {
            editor.sceneTesting = true;
            editor.movieFrame = 0;
            editor.sceneTrace = "";
            editor.movieTicket = editor.movieTicket + 1;
            var ticket = editor.movieTicket;
            editor.sceneNotice = "Building test movie";
            editor.movieOutput = "Building test movie…";
            var window = _root.openDesktopMovieWindow(editor, editor.movieOutput);
            var ordered = _root.stopDesktopSVGPlayback(editor);
            var focus = editor.frame[9][12];
            if (slot) {
                focus = slot;
            }
            var queued = _root.queueDesktopEditorJob(editor, ["movieSnapshot", focus], function(reply) {
                if (!editor.closed * editor.sceneTesting * !(ticket - editor.movieTicket)) {
                    editor.sceneMovieRate = reply[3]; // EN/RU: Guest FPS from snapshot / кадров/с снимка.
                    var task = _root.buildDesktopSVGTest(reply[2], _root.buildDesktopSVGMovie,
                        _root.desktopSVGMovieTools(), [focus, reply[4]]);
                    editor.movieTask = task;
                    var watched = task.onDone(function(result) {
                        if (!editor.closed * editor.sceneTesting * !(ticket - editor.movieTicket)) {
                            editor.movieTask = false;
                            if (!result.status * !!result.value) {
                                var data = result.value;
                                if (data.indexOf("!")) {
                                    editor.sceneMovie = hostInput.openMoviePreview(data);
                                    if (editor.sceneMovie) {
                                        editor.sceneNotice = "";
                                        var waiting = _root.updateDesktopSVGTestOutput(editor, "Running. Waiting for trace()…");
                                        var played = _root.advanceDesktopSVGTest(editor);
                                    } else {
                                        var failed = _root.failDesktopSVGTest(editor, "Could not open the test movie");
                                    }
                                } else {
                                    var failed = _root.failDesktopSVGTest(editor, data.substr(1));
                                }
                            } else {
                                var failed = _root.failDesktopSVGTest(editor, "Could not build the test movie");
                            }
                        }
                    });
                }
            });
        } else {
            editor.sceneNotice = "Test requires a graphical player";
        }
    }
};
