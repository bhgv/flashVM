// Copyright (c) 2026 bhgv
// EN: Apply scene properties and ordered library commands on the SVG owner.
// RU: Применять свойства сцены и команды библиотеки у владельца SVG.


// EN: Install scene commands bound to this model and its path finisher.
// RU: Установить команды, связанные с этой моделью и завершением пути.
desktopSVGSceneCommands = function(model, finish) {

    // EN: Apply an ordered scene command after completing any pending path.
    // RU: Выполнить команду сцены после завершения начатого пути.
    model.sceneCommand = function(job) {
        var completed = finish();
        var scene = model.sceneValue();
        var mode = job[2];
        if (!mode.indexOf("align")) {
            var aligned = model.alignSelection(job[3]);
        }
        if (!mode.indexOf("boolean")) {
            var computed = model.booleanSelection(job[3]);
        }
        if (!mode.indexOf("symbolEdit")) {
            if (!(model.symbolSlot - job[3])) {
                var exited = model.leaveSymbol();
            } else {
                var opened = model.openSymbol(job[3]);
            }
        }
        if (!mode.indexOf("symbolExit")) {
            var exited = model.leaveSymbol();
        }
        var layerChanged = model.layerAction(mode, job[3], scene);
        var libraryChanged = model.libraryAction(mode, job[3], job[4], scene);
        if (!mode.indexOf("linkFrame") + !mode.indexOf("clearFrame")) {
            var linked = model.linkFrame(scene, job[3], !mode.indexOf("clearFrame"));
        }
    };


    // EN: Validate a field against the worker's current document identity.
    // RU: Проверить поле в текущем документе потока.
    model.fieldCommand = function(op, identity, value) {
        var error = "";
        if (!op.indexOf("frameLabel")) {
            error = model.putFrameLabel(model.sceneValue(), identity, value);
        }
        if (!op.indexOf("name")) {
            error = model.nameObject(identity, value);
        }
        if (!op.indexOf("movieTiming")) {
            error = model.putMovieTiming(model.sceneValue(), identity, value);
        }
        if (!op.indexOf("objectGeometry")) {
            error = model.putGeometry(identity, value);
        }
        if (!op.indexOf("objectStyle")) {
            error = model.putStyle(identity, value);
        }
        return error;
    };

};
