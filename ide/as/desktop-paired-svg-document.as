// Copyright (c) 2026 bhgv
// EN: Compose one document's mutable state and immutable editing helpers.
// RU: Собирать состояние документа и его функции редактирования.


// EN: Set up the document reducer with functions copied into its own worker.
// RU: Подготовить обработчик документа с функциями, скопированными в его поток.
desktopSVGDocument = function(builders, operations, nativeGeometry, scene) {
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
    var model = makeModel();
    makeNames(model);
    var objects = operations[6];
    var codec = makeCodec(objects[6]);
    var primes = makePrimitives(model);
    var camera = makeCamera(model);
    var bounds = nativeGeometry[0];
    var makeTimeline = scene[0][0];
    var makeLimits = scene[1];
    var makeSymbols = scene[2];
    var makeCover = scene[3];
    var makeSceneFile = scene[4];
    var makeLayerAction = scene[5][0];
    var makeLibraryAction = scene[6][0];
    var scripts = scene[7];
    var makeClipboard = scripts[0];
    var makeTween = scripts[1];
    var makeMovie = scripts[2];
    var makeGroups = scripts[3];
    var order = scripts[4];
    var makeActions = scripts[5];
    var makeRead = scripts[6];
    var makeLabels = scripts[7];
    makeTimeline(model);
    makeTween(model, scene[0][1], scene[0][2]);
    makeMovie(model);
    makeActions(model);
    makeLabels(model);
    makeLimits(model);
    makeSymbols(model, bounds, operations[7][7]);
    makeGroups(model, bounds);
    var cover = makeCover(model, codec[2]);
    model.sceneFile = makeSceneFile(model, codec, cover, makeRead);
    model.layerAction = makeLayerAction(model, scene[5][1]);
    model.libraryAction = makeLibraryAction(model, bounds, scene[6][1]);
    var extra = nativeGeometry[6];
    var nodeGeometry = nativeGeometry[7];
    var clips = scene[6][2];
    var makeClip = clips[0];
    var clipProperties = clips[1];
    var clipClipboard = clips[2];
    var clipTimeline = clips[3];
    var assetFrames = clips[4];
    clipTimeline(model);
    model.assetFrames = assetFrames;
    var installClipTool = clips[5];
    installClipTool(model);
    installClipTool = clips[6];
    installClipTool(model);
    model.assetOrder = function(library, root) {
        return order(library, root, assetFrames);
    };
    makeClip(model, nativeGeometry[2], extra[1]);
    clipProperties(model);
    clipClipboard(model, codec[3]);
    makeClipboard(model, codec[3]);
    var align = objects[0];
    var makeBoolean = objects[1];
    var editSymbol = objects[4];
    editSymbol(model);
    var makeStyle = objects[5];
    makeStyle(model);
    makeStyle = operations[7][0];
    makeStyle(model, nativeGeometry[2], extra[1]);
    makeStyle = operations[7][1];
    makeStyle(model, bounds, [operations[7][3], operations[7][6]]);
    model.alignSelection = function(mode) {
        var aligned = align(model, bounds, nativeGeometry[2], extra[1], mode);
    };
    var mergeTools = operations[5];
    var booleanGeometry = objects[7];
    model.booleanSelection = makeBoolean(model, [nodeGeometry[4], booleanGeometry[0], objects[2], objects[3],
        booleanGeometry[1], booleanGeometry[2]]);
    var mergeFills = mergeTools[4];
    model.mergeFills = mergeFills(bounds, model.unionFills);
    var makePicker = extra[2];
    var makeMarquee = extra[3];
    var hit = makePicker(model, bounds, [nodeGeometry[4], nodeGeometry[5], nodeGeometry[6]]);
    var selector = makeSelection(model, bounds, nativeGeometry[1], hit,
        makeMarquee(model, bounds), operations[7][8]);
    var makePen = extra[5];
    var pen = makePen(model, primes[1]);
    var nodes = makeNodes(model, extra[0], [nodeGeometry[0], nodeGeometry[1], nodeGeometry[2], extra[4]]);
    var tools = makeTools(model, primes[2], camera[0], nodes);
    var gesture = makeGesture(model, primes, camera,
        [selector, nativeGeometry[2], extra[1], nodeGeometry[3], nodeGeometry[0], nodeGeometry[1], pen,
            [operations[7][4], operations[7][5], operations[9], operations[10]]]);
    var makeMerge = mergeTools[0];
    var merge = makeMerge(model, [bounds, mergeTools[1], mergeTools[2], mergeTools[3]]);
    var ink = makeInk(codec[0], primes[1], nativeGeometry[3], merge);
    var plan = makePlan(model, bounds, nativeGeometry[4], nativeGeometry[5]);
    var makeCommands = operations[7][2];
    makeCommands(model, primes[2]);
    makeCommands = operations[4];
    return makeCommands(model, codec, tools, gesture, ink, plan, primes[2]);
};
