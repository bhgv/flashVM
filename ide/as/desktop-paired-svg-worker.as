// Copyright (c) 2026 bhgv
// EN: Run one sleeping system thread for each live SVG document.
// RU: Запускать по одному ожидающему системному потоку на живой SVG-документ.


// EN: Start the pane worker with copied factories and an ordered file snapshot.
// RU: Запустить поток панели со скопированными функциями и снимком файла.
startDesktopSVG = function(editor, source) {
    var command = false;
    var response = false;
    var work = asinc function(builders, operations, nativeGeometry, scene) {
        var makeModel = builders[0];
        var makeCodec = builders[1];
        var makePrimitives = builders[2];
        var makeCamera = builders[3];
        var makeSelection = builders[4];
        var makeNodes = builders[5];
        var makeNames = builders[6];
        var makeTools = operations[0];
        var makeGesture = operations[1];
        var makeInk = operations[2];
        var makePlan = operations[3];
        var makeCommands = operations[4];
        var model = makeModel();
        var names = makeNames(model);
        var codec = makeCodec();
        var primes = makePrimitives(model);
        var camera = makeCamera(model);
        var bounds = nativeGeometry[0];
        var makeTimeline = scene[0];
        var makeLimits = scene[1];
        var makeSymbols = scene[2];
        var makeCover = scene[3];
        var makeSceneFile = scene[4];
        var makeLayerAction = scene[5][0];
        var makeLibraryAction = scene[6];
        var scripts = scene[7];
        var makeClipboard = scripts[0];
        var makeTween = scripts[1];
        var makeMovie = scripts[2];
        var makeGroups = scripts[3];
        model.assetOrder = scripts[4];
        var makeActions = scripts[5];
        var makeRead = scripts[6];
        var makeLabels = scripts[7];
        var timeline = makeTimeline(model);
        var tween = makeTween(model);
        var movie = makeMovie(model);
        var actions = makeActions(model);
        var labels = makeLabels(model);
        var limits = makeLimits(model);
        var symbols = makeSymbols(model, bounds);
        var groups = makeGroups(model, bounds);
        var cover = makeCover(model, codec[2]);
        model.sceneFile = makeSceneFile(model, codec, cover, makeRead);
        model.layerAction = makeLayerAction(model, scene[5][1]);
        model.libraryAction = makeLibraryAction(model, bounds);
        var clipboard = makeClipboard(model, codec[3]);
        var picker = makeSelection(model, bounds, nativeGeometry[1]);
        var extra = nativeGeometry[6];
        var nodeGeometry = nativeGeometry[7];
        var nodes = makeNodes(model, extra[0], [nodeGeometry[0], nodeGeometry[1], nodeGeometry[2]]);
        var tools = makeTools(model, primes[2], camera[0], nodes);
        var gesture = makeGesture(model, primes, camera,
            [picker, nativeGeometry[2], extra[1], nodeGeometry[3], nodeGeometry[0], nodeGeometry[1]]);
        var mergeTools = operations[5];
        var makeMerge = mergeTools[0];
        var merge = makeMerge(model, [bounds, mergeTools[1], mergeTools[2], mergeTools[3]]);
        var ink = makeInk(codec[0], primes[1], nativeGeometry[3], merge);
        var plan = makePlan(model, bounds, nativeGeometry[4], nativeGeometry[5]);
        var run = makeCommands(model, codec, tools, gesture, ink, plan, primes[2]);
        var sequence = 0;
        while (true) {
            var job = command;
            if (!!job * Math.max(0, job[0] - sequence)) {
                sequence = job[0];
                if (!job[1].indexOf("ink")) {
                    // EN: Keep the copied stroke in job while the sender releases its capture.
                    // RU: Держать копию мазка в job, пока отправитель освобождает захват.
                    response = [sequence, "accepted"];
                    while (command) {
                        var released = Async.wait();
                    }
                }
                response = run(job);
            } else {
                var wake = Async.wait();
            }
        }
    };
    editor.sequence = 0;
    editor.movieTicket = 0;
    editor.send = function(message) {
        command = message;
    };
    var observed = response.onChangeVarAsinc(function(previous, current) {
        if (!editor.closed * !!editor.pending * !(editor.sequence - current[0])) {
            if (!current[1].indexOf("accepted")) {
                command = false;
            } else {
                var job = editor.pending;
                editor.pending = false;
                if (job[1]) {
                    var callback = job[1];
                    var received = callback(current);
                } else {
                    var applied = _root.applyDesktopSVG(editor, current);
                }
                var next = _root.sendDesktopEditorJob(editor);
                var preview = _root.pumpDesktopSVGOnion(editor);
            }
        }
    });
    var at = 0;
    var opening = [];
    while (Math.max(0, source.length - at)) {
        var part = source.substr(at, 16384);
        at = at + part.length;
        var queued = opening.push([["load", part, !(at - source.length)], false]);
    }
    editor.queue = opening.concat(editor.queue);
    editor.task = work([_root.desktopSVGModel, _root.desktopSVGCodec, _root.desktopSVGPrimitives,
        _root.desktopSVGCamera, _root.desktopSVGSelection, _root.desktopSVGNodes, _root.desktopSVGNames],
        [_root.desktopSVGTools, _root.desktopSVGGesture, _root.desktopSVGBrush, _root.desktopSVGPlan,
            _root.desktopSVGCommands,
            [_root.desktopSVGMerge, _root.desktopSVGStrip, _root.desktopSVGClipContour, _root.desktopSVGClipEdge]],
        [_root.desktopSVGBounds, _root.desktopSVGAnchor, _root.desktopSVGTransform, _root.desktopSVGCapsule,
            [_root.desktopSVGPathPlan, _root.desktopSVGOnionModel], _root.desktopSVGSelectionHints,
            [_root.desktopSVGNodeMutation, _root.desktopSVGTransformPoint],
            [_root.desktopSVGNodeArms, _root.desktopSVGReflectHandle, _root.desktopSVGNodeCut, _root.desktopSVGNodeMotion]],
        [_root.desktopSVGTimeline, _root.desktopSVGSceneLimits, _root.desktopSVGSymbols,
            _root.desktopSVGSceneCover, _root.desktopSVGSceneFile, [_root.desktopSVGLayerActions, _root.desktopSVGKeyRetime],
            _root.desktopSVGLibraryActions,
            [_root.desktopSVGClipboardModel, _root.desktopSVGTween, _root.desktopSVGMovie,
                _root.desktopSVGGroups, _root.desktopSVGAssetOrder, _root.desktopSVGFrameModel,
                _root.desktopSVGSceneRead, _root.desktopSVGFrameLabels]]);
    var watched = editor.task.onDone(function(result) {
        editor.task = false;
        editor.pending = false;
        var removed = response.onChangeVarAsinc(null);
        if (!editor.closed) {
            var failed = _root.desktopEditorError(editor, "SVG editor stopped");
        }
    });
    var sent = _root.sendDesktopEditorJob(editor);
};
