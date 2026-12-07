// Copyright (c) 2026 bhgv
// EN: Verify independent API reference sections with their live operations.
// RU: Проверить отдельные разделы справочника и их реальные операции.


// EN: Compare the live fs and Styx file results and check both help topics.
// RU: Сравнить результаты файловых вызовов fs и Styx и проверить обе статьи.
referenceTestFiles = function() {
    var file = fs.open("/sample.as2", "r");
    var bytes = file.read(64);
    var retired = file.close();
    var mounted = vfs.read("/sample.as2", 0, 64);
    var info = fs.stat("/sample.as2");
    var entry = _root.desktopCodeBuiltinEntry("as2", "vfs.read");
    var article = _root.desktopCodeHelpPage("as2", entry, 1);
    var module = _root.desktopCodeBuiltinEntry("limbo", "Sys.write");
    var writer = _root.desktopCodeHelpPage("limbo", module, 1);
    var match = _root.desktopReferenceMatches("as2", 0, "thread", 1);
    var limbo = _root.desktopReferenceMatches("limbo", 0, "worker reference", 1);
    var declaration = !!(article.indexOf("vfs.read(") + 1);
    var example = !!(writer.indexOf("sys->write(fd, text, len text)") + 1);
    var status = !mounted[0] * !(bytes.length - mounted[1].length);
    var length = !(info[1] - bytes.length) * !!bytes.length;
    var pause = thread.sleepMs(0);
    var cwd = vfs.pwd();
    var alias = os.pwd();
    var retired = !styxRpc * !styxrpc * !thread.run_suspended * !thread.sleepms * !thread.sleepus;
    return retired * !cwd.indexOf(alias) * declaration * example * status * length * !match[0][0].indexOf("thread") * !limbo.length;
};


// EN: Check both shelves and compare UTF-16 offsets with an actual native string.
// RU: Проверить обе полки и сверить смещения UTF-16 с настоящей нативной строкой.
referenceTestCollections = function() {
    var method = _root.desktopCodeBuiltinEntry("as2", "String.scalarOffset");
    var article = _root.desktopCodeHelpPage("as2", method, 1);
    var property = _root.desktopCodeBuiltinEntry("as2", "String.length");
    var numbers = [30, 10, 20];
    var indices = numbers.sort(Array.NUMERIC + Array.RETURNINDEXEDARRAY);
    var text = "A" + String.fromCharCode(55357, 56898) + "B";
    var split = text.scalarOffset(2);
    var suffix = text.slice(split);
    var order = indices.join();
    return !(method[6] - 2) * !(property[6] - 1) * !!(article.toLowerCase().indexOf("суррогатная пара") + 1) *
        !(split - 3) * !suffix.indexOf("B") * !order.indexOf("1,2,0") * !(numbers[0] - 30);
};


// EN: Open the illustrated clip help and follow its local hit-test article.
// RU: Открыть иллюстрированную справку о клипе и перейти к статье о попадании.
referenceTestMovieClip = function(editor) {
    var entry = _root.desktopCodeBuiltinEntry("as2", "MovieClip");
    var extension = _root.desktopCodeBuiltinEntry("as2", "MovieClip.snapshotBitmap");
    _root.showDesktopCodeHelp(editor, entry);
    var note = editor.helpNote;
    var shown = !!note.pane.referenceFigure;
    _root.followDesktopReference(note, [0, 0, "MovieClip.hitTest.md"]);
    var history = note.reference.history;
    var visit = history[note.reference.index];
    var article = visit[1];
    return shown * !visit[0].indexOf("MovieClip.hitTest") * !(extension[6] - 2) *
        !!(article.indexOf("shapeFlag") + 1) * !!(article.indexOf("эффективного") + 1);
};


// EN: Check the updated format contract against a real formatted text span.
// RU: Сверить обновлённый контракт форматирования с реальным диапазоном текста.
referenceTestTextField = function(editor) {
    var method = _root.desktopCodeBuiltinEntry("as2", "TextField.setTextFormat");
    var depth = _root.desktopCodeBuiltinEntry("as2", "TextField.getDepth");
    var article = _root.desktopCodeHelpPage("as2", method, 1);
    var entry = _root.desktopCodeBuiltinEntry("as2", "TextField");
    _root.showDesktopCodeHelp(editor, entry);
    var figure = !!editor.helpNote.pane.referenceFigure;
    var pane = _root.createEmptyMovieClip("referenceTextProbe", 123);
    var field = pane.createTextField("caption", 12, 0, 0, 90, 24);
    field.html = true;
    field.htmlText = "<font color='#346799'>A</font>B";
    var format = field.getTextFormat(0, 1);
    pane.removeMovieClip();
    return figure * !(depth[6] - 1) * !(format.color - 3434393) *
        !!(article.indexOf("цвет и подчёркивание") + 1);
};


// EN: Check the raster reference and construct real bitmaps through their public factories.
// RU: Проверить справку о растре и создать изображения через публичные фабрики.
referenceTestBitmapData = function(editor) {
    var bitmap = _root.desktopCodeBuiltinEntry("as2", "flash.display.BitmapData");
    var decode = _root.desktopCodeBuiltinEntry("as2", "flash.display.BitmapData.decodeImage");
    _root.showDesktopCodeHelp(editor, bitmap);
    var note = editor.helpNote;
    var diagram = !!note.pane.referenceFigure;
    _root.followDesktopReference(note, [0, 0, "flash.display.BitmapData.applyFilter.md"]);
    var visit = note.reference.history[note.reference.index];
    var source = flash.display.BitmapData(2, 1, false, 3434393);
    var target = flash.display.BitmapData(4, 2, false, 0);
    var offset = flash.geom.Point(1, 0);
    target.copyPixels(source, source.rectangle, offset);
    return diagram * !(decode[6] - 2) * !visit[0].indexOf("flash.display.BitmapData.applyFilter") *
        !!(visit[1].indexOf("undefined при успехе") + 1) * !(target.getPixel(1, 0) - 3434393);
};


// EN: Check the filter package, stop properties and independent scene copies.
// RU: Проверить пакет фильтров, параметры градиента и отдельные копии для сцены.
referenceTestRasterFilters = function(editor) {
    var packageHelp = _root.desktopCodeBuiltinEntry("as2", "flash.filters");
    var ramps = _root.desktopCodeBuiltinEntry("as2", "flash.filters.GradientBevelFilter.colors");
    _root.showDesktopCodeHelp(editor, packageHelp);
    var figure = !!editor.helpNote.pane.referenceFigure;
    var article = _root.desktopCodeHelpPage("as2", ramps, 1);
    var candidates = _root.desktopReferenceMatches("as2", 1, "GradientBevelFilter.colors", 1);
    var layer = _root.createEmptyMovieClip("referenceFilterProbe", 123);
    var effect = flash.filters.BlurFilter(3, 5, 1);
    layer.filters = [effect];
    effect.blurX = 9;
    var applied = layer.filters;
    var kept = applied[0].blurX;
    layer.removeMovieClip();
    return figure * !(ramps[6] - 1) * !(kept - 3) * !!(article.indexOf("до 15") + 1) *
        !candidates[0][0].indexOf("flash.filters.GradientBevelFilter.colors") * _root.referenceTestGeometry(editor);
};


// EN: Open the mounted matrix article and follow its method link from the index.
// RU: Открыть статью о матрице из тома и перейти к методу из индекса.
referenceTestGeometry = function(editor) {
    var entry = _root.desktopCodeBuiltinEntry("as2", "flash.geom.Matrix");
    var field = _root.desktopCodeBuiltinEntry("as2", "flash.geom.Matrix.tx");
    _root.showDesktopCodeHelp(editor, entry);
    var note = editor.helpNote;
    var diagram = !!note.pane.referenceFigure;
    var matches = _root.desktopReferenceMatches("as2", 1, "Matrix.concat", 1);
    _root.followDesktopReference(note, [0, 0, "flash.geom.Matrix.concat.md"]);
    var visit = note.reference.history[note.reference.index];
    var matrix = new flash.geom.Matrix();
    matrix.translate(10, 4);
    var result = matrix.transformPoint(new flash.geom.Point(2, 3));
    var constructors = [Error];
    var index = 0;
    var error = new constructors[index++]("reference");
    return diagram * !(field[6] - 1) * !matches[0][0].indexOf("flash.geom.Matrix.concat") *
        !!(visit[1].indexOf("применяемое вторым") + 1) * !(result.x - 12) * !(result.y - 7) *
        !(index - 1) * !error.toString().indexOf("reference") * _root.referenceTestVolumes(editor);
};
