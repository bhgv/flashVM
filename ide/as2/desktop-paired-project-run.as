// Copyright (c) 2026 bhgv
// EN: Present exact IDE build artifacts using the existing movie and source viewers.
// RU: Показывать точные результаты сборки в штатных окнах ролика и исходника.

desktopRunTransfer = false; // Pending counted launch record from the paired IDE.
desktopDisDraft = false; // Last exact source snapshot of a locally debugged Dis program.
desktopDisIncludes = []; // Named workspace snapshots admitted with desktopDisDraft.


// EN: Return one admitted local snapshot, including an empty editor buffer.
// RU: Вернуть принятый снимок локального исходника, включая пустой буфер.
desktopLocalDisSource = function(path) {
    var source = desktopDisIncludes[path];
    if (desktopDisDraft && desktopDisDraft[0] == path) {
        source = [desktopDisDraft[1]];
    }
    return source;
};


// EN: Consume a single counted record and publish it only when complete.
// RU: Принять запись с длиной и передать её дальше только после полной сборки.
recvDesktopRunAsset = function(wire) {
    var mode = ("0x" + wire.substr(29, 8)) * 1;
    var offset = ("0x" + wire.substr(37, 8)) * 1;
    var total = ("0x" + wire.substr(45, 8)) * 1;
    var part = wire.substr(53);
    if (offset == 0) {
        desktopRunTransfer = [mode, total, ""];
    }
    var transfer = desktopRunTransfer;
    if (transfer && transfer[0] == mode && transfer[1] == total &&
        offset == transfer[2].length && total <= 9000000 && offset + part.length <= total) {
        transfer[2] = transfer[2] + part;
        if (transfer[2].length == total) {
            desktopRunTransfer = false;
            var fields = transfer[2].split("\n");
            if (fields.length == 4 || (mode == 3 && fields.length == 5)) {
                var accepted = _root.acceptDesktopRunAsset(mode, fields);
            }
        }
    } else {
        desktopRunTransfer = false;
    }
};


// EN: Route a complete source snapshot or an independently compiled movie.
// RU: Передать полный снимок исходника либо отдельно собранный ролик.
acceptDesktopRunAsset = function(mode, fields) {
    var name = _root.desktopFrameUTF8Text(_root.desktopFrameBytes(fields[0]), String);
    if (mode == 5) {
        var stored = _root.acceptDesktopAttachedSource(name, fields[1]);
    } else {
        if (name.indexOf("k") == 0) {
            if (mode == 1) {
                var text = _root.desktopFrameUTF8Text(_root.desktopFrameBytes(fields[1]), String);
                desktopDisIncludes = [];
                if (name.length > 1 && fields[2] * 1 > 0) {
                    desktopDisDraft = [name.substr(1), text.substr(1), fields[2] * 1];
                    desktopMovieDebugger = false;
                    desktopDebugMenuAttached = true;
                } else {
                    desktopDisDraft = false;
                }
            } else {
                if (mode == 4) {
                    var text = _root.desktopFrameUTF8Text(_root.desktopFrameBytes(fields[1]), String);
                    if (text.indexOf("k") == 0) {
                        desktopDisIncludes[name.substr(1)] = [text.substr(1)];
                    }
                } else {
                    var opened = _root.runDesktopProgramMovie(mode, name.substr(1), fields);
                }
            }
        }
    }
};


// EN: Recover the ordered names and frozen source rows from an ABC build.
// RU: Извлечь упорядоченные имена и замороженные исходники сборки ABC.
desktopABCProjectSources = function(editor, symbols, entry) {
    var manifest = "1 " + entry;
    if (symbols.substr(0, 10) == "414243310a") {
        var index = _root.desktopFrameUTF8Text(_root.desktopFrameBytes(symbols), String);
        var rows = index.substr(6).split("\n");
        var paths = [];
        var part = 0;
        manifest = "";
        while (part < rows.length) {
            var row = rows[part];
            var split = row.indexOf(" ");
            if (split > 0) {
                var unit = part + 1;
                var path = _root.desktopFrameUTF8Text(_root.desktopFrameBytes(row.substr(0, split)), String);
                paths[unit] = path.substr(1);
                manifest = manifest + unit + " " + row.substr(split + 1) + "\n";
            }
            part = part + 1;
        }
        editor.movieSourcePaths = paths;
    }
    return manifest;
};


// EN: Start a compiled ActionScript program in the same player used for scenes.
// RU: Запустить собранную программу ActionScript в том же плеере, что и сцены.
runDesktopProgramMovie = function(mode, path, fields) {
    var editor = desktopProgramMovie;
    if (editor) {
        var closed = _root.stopDesktopSVGTest(editor);
    }
    editor = [];
    editor.movieStandalone = true;
    editor.movieLaunchFields = fields;
    editor.movieProject = "";
    if (fields.length == 5) {
        editor.movieProject = fields[4];
    }
    editor.movieAppliedSources = [];
    editor.movieSourceLabel = path;
    editor.movieLanguage = path.substr(path.length - 3);
    if (editor.movieLanguage != "as1" && editor.movieLanguage != "as3") {
        editor.movieLanguage = "as2";
    }
    editor.sceneTesting = true;
    editor.sceneDebug = mode == 3 || mode == 6;
    editor.sceneTrace = "";
    editor.movieOutput = "Opening compiled movie…";
    editor.sceneMovieRate = 12;
    desktopProgramMovie = editor;
    var window = _root.openDesktopMovieWindow(editor, editor.movieOutput);
    var output = _root.showDesktopSVGTestOutput(editor);
    var data = fields[3];
    if (editor.sceneDebug) {
        var manifest = "";
        if (mode == 6) {
            manifest = _root.desktopABCProjectSources(editor, fields[1], "");
        } else {
            manifest = _root.desktopABCProjectSources(editor, fields[2], fields[1]);
        }
        data = data + "\n" + fields[2] + "\n\n" + manifest;
    }
    var started = _root.launchDesktopSVGGuest(editor, data);
};


// EN: Build the selected scene snapshot via the normal linker and report its result.
// RU: Собрать снимок выбранной сцены штатным линкером и показать результат.
buildDesktopSelectedScene = function(editor, compileOnly) {
    var focus = editor.frame[9][12];
    editor.movieOutput = "Building scene…";
    var displayed = _root.showDesktopSVGTestOutput(editor);
    var queued = _root.queueDesktopEditorJob(editor, ["movieSnapshot", focus], function(reply) {
        if (!editor.closed) {
            var task = _root.buildDesktopSVGTest(reply[2], _root.buildDesktopSVGMovie,
                _root.desktopSVGMovieTools(editor.frameActions), [focus, reply[4]], false);
            editor.shelfBuild = task;
            var watched = task.onDone(function(result) {
                if (!editor.closed && editor.shelfBuild == task) {
                    editor.shelfBuild = false;
                    var message = "Build failed";
                    var data = result.value;
                    if (!result.status && data) {
                        if (data.indexOf("!") == 0) {
                            message = data.substr(1);
                        } else {
                            message = "Scene built";
                            if (compileOnly) {
                                message = "Scene compilation passed";
                            }
                            editor.movieCache = [reply[5] + "|" + focus + "|" + reply[4] + "|false", data];
                        }
                    }
                    var shown = _root.updateDesktopSVGTestOutput(editor, message);
                }
            });
        }
    });
};


// EN: Route the four shelf actions for the selected Flash scene.
// RU: Направить четыре команды полки выбранной сцене Flash.
routeDesktopProjectAction = function(action) {
    var scene = _root.activeDesktopSVG();
    var handled = false;
    if (scene && scene.frame) {
        if (action == 62 || action == 64) {
            if (action == 62 && scene.sceneTesting && !scene.sceneDebug) {
                var stopped = _root.stopDesktopSVGTest(scene, true);
            }
            if (!scene.sceneTesting || !!scene.sceneDebug != (action == 64)) {
                var started = _root.testDesktopSVGMovie(scene, 0, action == 64);
            }
            handled = true;
        }
        if (action == 3 || action == 63) {
            var built = _root.buildDesktopSelectedScene(scene, action == 63);
            handled = true;
        }
    }
    return handled;
};
