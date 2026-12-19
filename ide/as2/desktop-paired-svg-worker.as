// Copyright (c) 2026 bhgv
// EN: Run one sleeping system thread for each live SVG document.
// RU: Запускать по одному ожидающему системному потоку на живой SVG-документ.


// EN: Start the pane worker with copied factories and an ordered file snapshot.
// Local channels own one request and one reply. Each capture has a single writer.
// RU: Запустить поток панели со скопированными функциями и снимком файла.
// Локальные каналы хранят один запрос и один ответ. У каждого захвата один писатель.
startDesktopSVG = function(editor, source) {
    var commands = new Channel("local", 1);
    var replies = new Channel("local", 1);
    var commandSequence = 0;
    var replySequence = 0;
    var work = asinc function(ports, builders, operations, nativeGeometry, scene) {
        var requests = ports[0];
        var responses = ports[1];
        var prepare = builders[7];
        var run = prepare(builders, operations, nativeGeometry, scene);
        var sequence = 0;
        while (true) {
            if (commandSequence > sequence) {
                var job = requests.recv();
                sequence = job[0];
                var queuedReply = responses.send(run(job));
                replySequence = sequence;
            } else {
                var wake = Async.wait();
            }
        }
    };
    editor.sequence = 0;
    editor.movieTicket = 0;
    editor.movieCache = false;
    editor.frameActions = []; // EN/RU: Last validated code blocks / последние проверенные действия.
    editor.send = function(message) {
        var queuedCommand = commands.send(message);
        commandSequence = message[0];
    };
    var observed = replySequence.onChangeVarAsinc(function(previous, sequence) {
        if (!editor.closed && editor.pending && editor.sequence == sequence) {
            var current = replies.recv();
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
    });
    var at = 0;
    var opening = [];
    while (Math.max(0, source.length - at)) {
        var part = source.substr(at, 16384);
        at = at + part.length;
        var queued = opening.push([["load", part, !(at - source.length)], false]);
    }
    editor.queue = opening.concat(editor.queue);
    editor.task = work([commands, replies],
        [_root.desktopSVGModel, _root.desktopSVGCodec, _root.desktopSVGPrimitives,
        _root.desktopSVGCamera, _root.desktopSVGSelection, _root.desktopSVGNodes, _root.desktopSVGNames,
        _root.desktopSVGDocument],
        _root.desktopSVGWorkerOperations(),
        [_root.desktopSVGBounds, _root.desktopSVGAnchor, _root.desktopSVGTransform, _root.desktopSVGCapsule,
            [_root.desktopSVGPathPlan, _root.desktopSVGOnionModel], _root.desktopSVGSelectionHints,
            [_root.desktopSVGNodeMutation, _root.desktopSVGTransformPoint, _root.desktopSVGPicker, _root.desktopSVGMarquee,
                _root.desktopSVGJoinEnds, _root.desktopSVGPathPen],
            [_root.desktopSVGNodeArms, _root.desktopSVGReflectHandle, _root.desktopSVGNodeCut, _root.desktopSVGNodeMotion,
                _root.desktopSVGPolygons, _root.desktopSVGInside, _root.desktopSVGContourHit]],
        [[_root.desktopSVGTimeline, _root.desktopSVGShapeTween,
            [_root.desktopSVGShapeResample, _root.desktopSVGPolygons, _root.desktopSVGContourSamples]],
            _root.desktopSVGSceneLimits, _root.desktopSVGSymbols,
            _root.desktopSVGSceneCover, _root.desktopSVGSceneFile, [_root.desktopSVGLayerActions, _root.desktopSVGKeyRetime],
            [_root.desktopSVGLibraryActions, _root.desktopSVGLibraryPlace,
                [_root.desktopSVGClipModel, _root.desktopSVGClipProperties, _root.desktopSVGClipClipboard,
                    _root.desktopSVGClipTimeline, _root.desktopSVGAssetFrames, _root.desktopSVGLibraryRemove, _root.desktopSVGDebugEditModel]],
            [_root.desktopSVGClipboardModel, _root.desktopSVGTween, _root.desktopSVGMovie,
                _root.desktopSVGGroups, _root.desktopSVGAssetOrder, _root.desktopSVGFrameModel,
                [_root.desktopSVGSceneRead, _root.desktopSVGSceneRecordRead], _root.desktopSVGFrameLabels]]);
    var watched = editor.task.onDone(function(result) {
        var removed = replySequence.onChangeVarAsinc(null);
        var commandsClosed = commands.close();
        var repliesClosed = replies.close();
        var finished = _root.finishDesktopEditorWorker(editor);
        if (!editor.closed) {
            var failed = _root.desktopEditorError(editor, "SVG editor stopped");
        }
    });
    var sent = _root.sendDesktopEditorJob(editor);
};
