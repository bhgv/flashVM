// Copyright (c) 2026 bhgv
// EN: Run a frozen SWF and publish frames to the independent test window.
// RU: Проигрывать снимок SWF и публиковать кадры в независимом окне проверки.


// EN: Build the same bytes as export and return a copied primitive to the owner.
// RU: Собрать байты экспорта и вернуть владельцу копию в виде строки.
asinc function buildDesktopSVGTest(source, build, tools, focus, debug, drafts) {
    tools[0][13] = debug;
    tools[0][15] = drafts;
    var built = build(source, tools[0], tools[1], vfs, String, flash.display.BitmapData, focus, true);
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
        if (debug) {
            var head = parts[0];
            var movieSize = head[4] + 256 * head[5] + 65536 * head[6] + 16777216 * head[7];
            var split = movieSize * 2;
            if (movieSize >= 8 && split <= result.length) {
                var clips = built[3].join("\t").split("\n").join(" ").split("\r").join(" ");
                result = result.substring(0, split) + "\n" + result.substr(split) + "\n" + clips + "\n" + built[2];
            } else {
                result = "!Scene linker returned an invalid debug movie";
            }
        }
    }
    return result;
}


// EN: Close this pane's exact guest and invalidate delayed compilation callbacks.
// RU: Закрыть гостя данной панели и отменить отложенные ответы компиляции.
stopDesktopSVGTest = function(editor, keepWindow) {
    if (editor.sceneTesting) {
        editor.sceneTesting = false;
        if (editor.sceneDebug) {
            var watch = _root.retireDesktopMovieWatch(editor);
        }
        editor.sceneDebug = false;
        editor.movieClipTree = false;
        editor.movieClipDictionary = false;
        editor.movieRestart = false;
        editor.movieDebugEdits = false;
        editor.movieDebugDirty = false;
        editor.movieDebugDrafts = false;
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
            var asset = _root.cancelDesktopMovieAsset(editor.sceneMovie);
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
    var title = "Test Output";
    if (editor.sceneDebug) {
        title = "Debug Output";
    }
    if (editor.movieNote && !editor.movieNote.closed) {
        editor.movieNote.title = title;
        editor.movieNote.pane.caption.text = title;
    }
    editor.movieNote = _root.openDesktopFloatingNote(editor.movieNote, title, status,
        Math.max(100, desktopFrontWidth - 456), 54, true);
    editor.movieNote.debugOutput = editor.sceneDebug && editor;
    var shown = _root.presentDesktopEditor(false, true);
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
    if (!editor.movieStandalone) {
        var drawn = _root.paintDesktopSVGScenePanel(editor);
        var shown = _root.finishDesktopSVGFrame(editor);
    }
};


// EN: Request a guest tick and display only completed frames at the frozen rate.
// RU: Запросить такт гостя и показывать готовые кадры с частотой снимка ролика.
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
            if (frame * (changed + !!(frame - editor.movieFrame))) {
                editor.movieFrame = frame;
                var painted = _root.paintDesktopMovieWindow(window);
                var palette = editor.scenePalette;
                var status = palette.controls.status;
                if (!editor.movieStandalone * !!status * !(editor.sceneTab - 4) *
                    !editor.sceneNotice * !editor.frame[9][5]) {
                    var label = "Testing frame " + frame;
                    if (status.text != label) {
                        status.text = label;
                        var published = _root.presentDesktopEditor(palette);
                    }
                }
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


// EN: Toggle the requested player or switch modes with the same frozen revision.
// RU: Переключить выбранный плеер или сменить режим на той же зафиксированной ревизии.
testDesktopSVGMovie = function(editor, slot, debug) {
    var toggle = editor.sceneTesting * !(!!editor.sceneDebug - !!debug);
    if (editor.sceneTesting) {
        var stopped = _root.stopDesktopSVGTest(editor);
    }
    if (!toggle) {
        var available = !!hostInput.openMoviePreview;
        if (debug) {
            available = !!hostInput.openMovieDebug;
        }
        if (available) {
            editor.sceneTesting = true;
            editor.sceneDebug = !!debug;
            if (debug) {
                desktopMovieDebugger = editor;
                desktopDebugMenuAttached = false;
            }
            editor.movieDebugText = "";
            editor.movieFrame = 0;
            editor.sceneTrace = "";
            editor.movieTicket = editor.movieTicket + 1;
            var ticket = editor.movieTicket;
            editor.sceneNotice = "Preparing movie";
            editor.movieOutput = "Preparing movie…";
            var window = _root.openDesktopMovieWindow(editor, editor.movieOutput);
            var ordered = _root.stopDesktopSVGPlayback(editor);
            var focus = editor.frame[9][12];
            if (slot) {
                focus = slot;
            }
            if (debug) {
                editor.movieDebugFocus = focus;
            }
            var queued = _root.captureDesktopSVGTestSnapshot(editor, focus, ticket);
        } else {
            editor.sceneNotice = "Movie preview requires a graphical player";
        }
    }
};
